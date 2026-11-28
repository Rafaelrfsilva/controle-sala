/*
 * Monitor de Conforto da Sala - BlackBoard Wisdom (RoboCore)
 * ----------------------------------------------------------
 * Núcleo 1 (este arquivo): sensores, alarmes e interface local.
 * Núcleo 0 (nuvem.cpp): Wi-Fi, Firebase, histórico e comandos.
 *
 * A interface local e os alarmes funcionam sem internet (RNF01).
 * O loop não usa delay() longo (RNF02).
 */
#include <Arduino.h>
#include <Wire.h>
#include <time.h>
#include <U8g2lib.h>
#include <Adafruit_HTU21DF.h>
#include <Adafruit_APDS9960.h>
#include <SparkFun_MMA8452Q.h>
#include "config.h"
#include "estado.h"
#include "wisdom_som.h"
#if HABILITAR_NUVEM
#include "nuvem.h"
#endif

// ===== Estado compartilhado =====
Estado g;
SemaphoreHandle_t gMutex;
QueueHandle_t filaEventos;

// ===== Dispositivos =====
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_HTU21DF htu;
Adafruit_APDS9960 apds;
MMA8452Q accel;
bool htuOk = false, apdsOk = false, accelOk = false;

// ===== Telas =====
enum Tela { TELA_RESUMO, TELA_AMBIENTE, TELA_RUIDO, TELA_ALARME, TELA_CONEXAO, TELA_PERFIL, TELA_MENSAGEM, NUM_TELAS };
const char* NOMES_TELAS[] = {"Resumo", "Ambiente", "Ruido", "Alarme", "Conexao", "Perfil", "Mensagem"};

// ===== Perfis de uso =====
//   id         nome no OLED       tMin  tMax  umidMax luzMin limRuido
const PerfilUso PERFIS[NUM_PERFIS] = {
  {"estudos",  "Sala de estudos",  20,   25,   65,     300,   300},   // silêncio e boa luz
  {"academia", "Academia",         18,   24,   70,     200,   1200},  // mais fresca, música tolerada
  {"social",   "Area social",      20,   27,   70,     100,   800},   // conversa normal, luz ambiente
};
const char* NOMES_NIVEL[] = {"NORMAL", "ATENCAO", "ALARME"};

// ===== Cores do LED RGB =====
const char* NOMES_CORES[] = {"apagado", "vermelho", "verde", "azul", "amarelo", "ciano", "magenta", "branco"};
const uint8_t BITS_CORES[] = {0b000, 0b100, 0b010, 0b001, 0b110, 0b011, 0b101, 0b111};  // R G B
enum { COR_APAGADO = 0, COR_VERMELHO = 1, COR_VERDE = 2, COR_AZUL = 3, COR_AMARELO = 4 };

// Ordem de acendimento: do verde (ruído baixo) ao vermelho (acima do limite)
const int BAR_PINS[4] = {PIN_BAR_100, PIN_BAR_75, PIN_BAR_50, PIN_BAR_25};

// ===== Variáveis só da interface local (núcleo 1) =====
int tela = TELA_RESUMO;
bool telaLigada = true;
uint32_t ultimaInteracao = 0;

int micMin = 4095, micMax = 0;
uint32_t inicioJanela = 0;
float ruidoBase = 0;

int sliderRef = 0;
bool sliderPendente = false;
uint32_t sliderMudouEm = 0;
int sliderNovoLimite = 0;

bool botaoAnterior = false, longoDisparado = false;
uint32_t botaoDesde = 0, ultimaMudancaBotao = 0;

uint32_t ruidoAltoDesde = 0, tempForaDesde = 0, alarmeNormalDesde = 0, violacaoAte = 0;
float refX = 0, refY = 0, refZ = 1;
bool refIniciada = false;
bool proxAnterior = false;
const char* pedidoReconhecerLocal = nullptr;
int pedidoPerfilLocal = -1;
uint32_t ultimoBipAlarme = 0;

// Toca um som no buzzer (respeita HABILITAR_BUZZER)
void tocar(WisdomSom::Tipo tipo, bool interromper = false) {
#if HABILITAR_BUZZER
  if (interromper) WisdomSom::parar();
  WisdomSom::emitir(tipo);
#endif
}

// ---------------------------------------------------------------
// Funções públicas (declaradas em estado.h)
// ---------------------------------------------------------------
void emitirEvento(const char* tipo, const char* valor, bool alarme) {
  Evento e;
  strlcpy(e.tipo, tipo, sizeof(e.tipo));
  strlcpy(e.valor, valor, sizeof(e.valor));
  e.alarme = alarme;
  Serial.printf("[evento] %s: %s\n", tipo, valor);
  if (filaEventos) xQueueSend(filaEventos, &e, 0);   // fila cheia: descarta o novo
}

int perfilPorNome(const char* id) {
  for (int i = 0; i < NUM_PERFIS; i++) {
    if (strcmp(id, PERFIS[i].id) == 0) return i;
  }
  return -1;
}

void aplicarPerfil(Config& c, int perfil) {
  const PerfilUso& p = PERFIS[perfil];
  c.perfil = perfil;
  c.tempMin = p.tempMin;
  c.tempMax = p.tempMax;
  c.umidMax = p.umidMax;
  c.luzMin = p.luzMin;
  c.limRuido = p.limRuido;
}

int corPorNome(const char* nome) {
  for (int i = 0; i < 8; i++) {
    if (strcmp(nome, NOMES_CORES[i]) == 0) return i;
  }
  return -2;
}

// ---------------------------------------------------------------
// Saídas
// ---------------------------------------------------------------
void acenderRGB(int cor) {
  uint8_t b = BITS_CORES[cor];
  digitalWrite(PIN_RGB_R, ((b >> 2) & 1) != RGB_ATIVO_LOW);
  digitalWrite(PIN_RGB_G, ((b >> 1) & 1) != RGB_ATIVO_LOW);
  digitalWrite(PIN_RGB_B, (b & 1) != RGB_ATIVO_LOW);
}

void mostrarBargraph(int degraus) {
  for (int i = 0; i < 4; i++) digitalWrite(BAR_PINS[i], i < degraus ? HIGH : LOW);
}

void interagiu() {
  ultimaInteracao = millis();
  if (!telaLigada) {
    telaLigada = true;
    oled.setPowerSave(0);
  }
}

// ---------------------------------------------------------------
// Entradas
// ---------------------------------------------------------------
// 0 = nada, 1 = toque curto, 2 = toque longo
int lerBotao() {
  bool apertado = digitalRead(PIN_BOTAO) == (BOTAO_ATIVO_LOW ? LOW : HIGH);
  uint32_t agora = millis();
  int acao = 0;
  if (apertado != botaoAnterior && agora - ultimaMudancaBotao > 30) {   // debounce
    ultimaMudancaBotao = agora;
    botaoAnterior = apertado;
    if (apertado) {
      botaoDesde = agora;
      longoDisparado = false;
    } else if (!longoDisparado) {
      acao = 1;
    }
  }
  if (apertado && !longoDisparado && agora - botaoDesde >= TEMPO_TOQUE_LONGO_MS) {
    longoDisparado = true;
    acao = 2;
  }
  return acao;
}

// Amostra o microfone a cada volta do loop; a cada 50 ms devolve o pico-a-pico
bool atualizarMicrofone(float& nivel) {
  int v = analogRead(PIN_MIC);
  if (v < micMin) micMin = v;
  if (v > micMax) micMax = v;
  if (millis() - inicioJanela < 100) return false;
  nivel = max(0.0f, (float)(micMax - micMin) - ruidoBase);
  micMin = 4095;
  micMax = 0;
  inicioJanela = millis();
  return true;
}

void calibrarMicrofone() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);
  oled.drawStr(0, 12, "Calibrando ruido...");
  oled.drawStr(0, 28, "Silencio por 3 s");
  oled.sendBuffer();
  float soma = 0, nivel;
  int n = 0;
  uint32_t inicio = millis();
  inicioJanela = millis();
  while (millis() - inicio < 3000) {
    if (atualizarMicrofone(nivel)) {
      soma += nivel;
      n++;
    }
  }
  ruidoBase = n ? soma / n : 0;
  Serial.printf("Ruido de fundo: %.0f\n", ruidoBase);
}

// Escreve direto num registrador do APDS-9960 (endereço I2C 0x39)
void apdsEscrever(uint8_t reg, uint8_t valor) {
  Wire.beginTransmission(0x39);
  Wire.write(reg);
  Wire.write(valor);
  Wire.endTransmission();
}

const char* nomeGesto(uint8_t gesto) {
  switch (gesto) {
    case APDS9960_UP:    return "cima";
    case APDS9960_DOWN:  return "baixo";
    case APDS9960_LEFT:  return "esquerda";
    case APDS9960_RIGHT: return "direita";
    default:             return "?";
  }
}

// ---------------------------------------------------------------
// Alarmes (chamar com o estado travado)
// ---------------------------------------------------------------
void iniciarAlarme(const char* tipo, const char* valor) {
  if (g.alarmeAtivo) return;
  g.alarmeAtivo = true;
  g.alarmeReconhecido = false;
  strlcpy(g.alarmeTipo, tipo, sizeof(g.alarmeTipo));
  emitirEvento(tipo, valor, true);
  // Som diferente para cada alarme
  if (strcmp(tipo, "violacao") == 0) tocar(WisdomSom::SILVO_LONGO, true);
  else if (strcmp(tipo, "ruido_alto") == 0) tocar(WisdomSom::DUPLO_SILVO_BREVE, true);
  else tocar(WisdomSom::PAPA_CAPIM, true);
  ultimoBipAlarme = millis();
  tela = TELA_ALARME;
  interagiu();
}

// ---------------------------------------------------------------
// Display
// ---------------------------------------------------------------
void escreverQuebrado(const char* texto, int y0, int maxLinhas) {
  char linha[22];
  int len = strlen(texto), pos = 0;
  for (int l = 0; l < maxLinhas && pos < len; l++) {
    int n = min(21, len - pos);
    if (pos + n < len) {                       // tenta quebrar num espaço
      int corte = n;
      while (corte > 0 && texto[pos + corte] != ' ') corte--;
      if (corte > 0) n = corte;
    }
    memcpy(linha, texto + pos, n);
    linha[n] = 0;
    oled.drawStr(0, y0 + l * 11, linha);
    pos += n;
    while (pos < len && texto[pos] == ' ') pos++;
  }
}

void desenharTela(const Estado& s) {
  char b[40];
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tf);

  // Cabeçalho: nome da tela, Wi-Fi (W), nuvem (N) e posição
  snprintf(b, sizeof(b), "%s", NOMES_TELAS[tela]);
  oled.drawStr(0, 9, b);
  snprintf(b, sizeof(b), "%s %s %d/%d", s.wifiOk ? "W" : "-", s.nuvemOk ? "N" : "-", tela + 1, NUM_TELAS);
  oled.drawStr(128 - oled.getStrWidth(b), 9, b);
  oled.drawHLine(0, 11, 128);

  const Config& c = s.cfg;
  switch (tela) {
    case TELA_RESUMO:
      oled.setFont(u8g2_font_helvB12_tf);
      snprintf(b, sizeof(b), "Conforto %d/4", s.conforto);
      oled.drawStr(0, 29, b);
      oled.setFont(u8g2_font_6x10_tf);
      snprintf(b, sizeof(b), "Estado: %s", NOMES_NIVEL[s.nivel]);
      oled.drawStr(0, 43, b);
      snprintf(b, sizeof(b), "%.1fC %.0f%% ruido %.0f", s.temp, s.umid, s.ruido);
      oled.drawStr(0, 55, b);
      snprintf(b, sizeof(b), "Perfil: %s", PERFIS[c.perfil].nome);
      oled.drawStr(0, 64, b);
      break;

    case TELA_AMBIENTE:
      snprintf(b, sizeof(b), "Temp %5.1fC  [%.0f-%.0f]", s.temp, c.tempMin, c.tempMax);
      oled.drawStr(0, 25, b);
      snprintf(b, sizeof(b), "Umid %5.0f%%  [<%.0f]", s.umid, c.umidMax);
      oled.drawStr(0, 39, b);
      snprintf(b, sizeof(b), "Luz  %5dlx [>%d]", s.luz, c.luzMin);
      oled.drawStr(0, 53, b);
      break;

    case TELA_RUIDO: {
      snprintf(b, sizeof(b), "Nivel %.0f / lim %d", s.ruido, c.limRuido);
      oled.drawStr(0, 25, b);
      int larg = constrain((int)(s.ruido * 96 / max(1, c.limRuido)), 0, 127);
      oled.drawFrame(0, 31, 128, 10);
      oled.drawBox(0, 31, larg, 10);
      oled.drawVLine(96, 29, 14);               // marca do limite
      oled.drawStr(0, 54, "Slider ajusta limite");
      oled.drawStr(0, 64, "(nivel relativo)");
      break;
    }

    case TELA_ALARME:
      if (s.alarmeAtivo) {
        oled.setFont(u8g2_font_helvB12_tf);
        oled.drawStr(0, 29, s.alarmeTipo);
        oled.setFont(u8g2_font_6x10_tf);
        oled.drawStr(0, 43, s.alarmeReconhecido ? "Reconhecido" : "NAO reconhecido");
        oled.drawStr(0, 55, "Gesto p/ cima ou");
        oled.drawStr(0, 64, "segure o botao");
      } else {
        oled.drawStr(0, 30, "Nenhum alarme ativo");
        snprintf(b, sizeof(b), "Vibracao %.2fg", s.vibracao);
        oled.drawStr(0, 45, b);
      }
      break;

    case TELA_CONEXAO: {
      snprintf(b, sizeof(b), "Wi-Fi: %s %ddBm", s.wifiOk ? "ok" : "sem", s.rssi);
      oled.drawStr(0, 24, b);
      snprintf(b, sizeof(b), "IP: %s", s.ip[0] ? s.ip : "-");
      oled.drawStr(0, 35, b);
      if (s.nuvemOk) snprintf(b, sizeof(b), "Nuvem: ok (%lus)", (unsigned long)((millis() - s.ultimoEnvioMs) / 1000));
      else snprintf(b, sizeof(b), "Nuvem: offline");
      oled.drawStr(0, 46, b);
      struct tm t;
      if (getLocalTime(&t, 0)) strftime(b, sizeof(b), "%d/%m %H:%M:%S", &t);
      else snprintf(b, sizeof(b), "Hora: sem NTP");
      oled.drawStr(0, 57, b);
      snprintf(b, sizeof(b), "fw %s", FW_VERSION);
      oled.drawStr(80, 64, b);
      break;
    }

    case TELA_PERFIL: {
      const PerfilUso& p = PERFIS[c.perfil];
      oled.setFont(u8g2_font_helvB12_tf);
      oled.drawStr(0, 28, p.nome);
      oled.setFont(u8g2_font_6x10_tf);
      snprintf(b, sizeof(b), "T %.0f-%.0fC U<%.0f%% L>%d", c.tempMin, c.tempMax, c.umidMax, c.luzMin);
      oled.drawStr(0, 42, b);
      snprintf(b, sizeof(b), "Ruido lim %d", c.limRuido);
      oled.drawStr(0, 53, b);
      oled.drawStr(0, 64, "Segure botao: trocar");
      break;
    }

    case TELA_MENSAGEM:
      if (s.mensagem[0]) escreverQuebrado(s.mensagem, 24, 4);
      else oled.drawStr(0, 30, "Sem mensagens");
      break;
  }
  oled.sendBuffer();
}

// ---------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  gMutex = xSemaphoreCreateMutex();
  filaEventos = xQueueCreate(30, sizeof(Evento));

  for (int p : BAR_PINS) pinMode(p, OUTPUT);
  pinMode(PIN_RGB_R, OUTPUT);
  pinMode(PIN_RGB_G, OUTPUT);
  pinMode(PIN_RGB_B, OUTPUT);
  pinMode(PIN_BOTAO, INPUT_PULLUP);
  acenderRGB(COR_AZUL);                     // azul = inicializando
  analogReadResolution(12);

  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin();

  htuOk = htu.begin();
  apdsOk = apds.begin(100);          // 100 ms de integração para a luz
  if (apdsOk) {
    apds.enableProximity(true);
    apds.enableGesture(true);
    apds.enableColor(true);
    // A biblioteca não define o limiar de SAÍDA do modo gesto (GEXTH = 0).
    // Sem isso o sensor fica preso em gesto e para de medir luz e proximidade.
    apdsEscrever(0xAB, 0x04); // GCONF4: força sair do modo gesto e limpa a fila
    apdsEscrever(0xA0, 50);   // GPENTH: entra no modo gesto com a mão perto
    apdsEscrever(0xA1, 30);   // GEXTH: sai quando a mão se afasta
  }
  accelOk = accel.begin(Wire, 0x1D) || accel.begin(Wire, 0x1C);
  Serial.printf("HTU21D:%d APDS9960:%d MMA8452Q:%d\n", htuOk, apdsOk, accelOk);

#if HABILITAR_BUZZER
  if (!WisdomSom::iniciar()) Serial.println("Falha no PWM do buzzer");
#endif
  calibrarMicrofone();
  sliderRef = analogRead(PIN_SLIDER);   // posição inicial não muda o limite
  ultimaInteracao = millis();

  char v[48];
  snprintf(v, sizeof(v), "fw %s htu=%d apds=%d acc=%d", FW_VERSION, htuOk, apdsOk, accelOk);
  emitirEvento("inicio", v);
  Serial.printf("Perfil: %s\n", PERFIS[g.cfg.perfil].nome);

#if HABILITAR_NUVEM
  nuvemIniciar();
#endif
  tocar(WisdomSom::GALO_DE_CAMPINA);             // pronto
}

void loop() {
  uint32_t agora = millis();
#if HABILITAR_BUZZER
  WisdomSom::atualizar();                         // avança o som sem bloquear
#endif

  // ---------- 1. Entradas rápidas ----------
  int acaoBotao = lerBotao();
  uint8_t gesto = 0;
  if (apdsOk && apds.gestureValid()) gesto = apds.readGesture();

  static float ruido = 0, nivelJanela = 0;
  bool novaJanela = atualizarMicrofone(nivelJanela);
  if (novaJanela) ruido = 0.8f * ruido + 0.2f * nivelJanela;

  // ---------- 2. Sensores lentos ----------
  static uint32_t tHtu = 0, tLuz = 0, tProx = 0, tAcc = 0, tTela = 0, tSerial = 0;
  static float temp = NAN, umid = NAN, vib = 0;
  static int luz = 0, prox = 0, luzBruta = 0;
  bool violacao = false;

  if (htuOk && agora - tHtu >= 2000) {
    tHtu = agora;
    temp = htu.readTemperature();
    umid = htu.readHumidity();
  }
  if (apdsOk && agora - tLuz >= 500) {
    tLuz = agora;
    if (apds.colorDataReady()) {
      uint16_t r, gg, bb, cc;
      apds.getColorData(&r, &gg, &bb, &cc);
      luzBruta = cc;
      float lux = -0.32466f * r + 1.57837f * gg - 0.73191f * bb;
      luz = lux > 0 ? (int)lux : 0;
    }
  }
  if (apdsOk && agora - tProx >= 100) {
    tProx = agora;
    prox = apds.readProximity();
  }
  if (accelOk && agora - tAcc >= 50) {
    tAcc = agora;
    if (accel.available()) {
      float x = accel.getCalculatedX(), y = accel.getCalculatedY(), z = accel.getCalculatedZ();
      if (!refIniciada) { refX = x; refY = y; refZ = z; refIniciada = true; }
      float dx = x - refX, dy = y - refY, dz = z - refZ;
      vib = sqrtf(dx * dx + dy * dy + dz * dz);
      refX = 0.98f * refX + 0.02f * x;          // referência acompanha devagar
      refY = 0.98f * refY + 0.02f * y;
      refZ = 0.98f * refZ + 0.02f * z;
      if (vib > LIMIAR_VIOLACAO_G) violacao = true;
    }
  }

  // ---------- 3. Interação do usuário ----------
  bool perto = prox > LIMIAR_PROXIMIDADE;
  if (perto && !proxAnterior) {
    if (!telaLigada) emitirEvento("presenca", "tela acordada");
    interagiu();
  }
  proxAnterior = perto;

  if (gesto) {
    interagiu();
    if (gesto == APDS9960_RIGHT) tela = (tela + 1) % NUM_TELAS;
    else if (gesto == APDS9960_LEFT) tela = (tela + NUM_TELAS - 1) % NUM_TELAS;
    else if (gesto == APDS9960_UP) pedidoReconhecerLocal = "gesto";
    else if (gesto == APDS9960_DOWN) tela = TELA_RESUMO;
    emitirEvento("gesto", nomeGesto(gesto));
  }
  if (acaoBotao == 1) {
    interagiu();
    tela = (tela + 1) % NUM_TELAS;
    emitirEvento("botao", "curto");
  } else if (acaoBotao == 2) {
    interagiu();
    if (tela == TELA_PERFIL) {
      pedidoPerfilLocal = -2;                  // troca para o próximo perfil
    } else {
      pedidoReconhecerLocal = "botao";
    }
    emitirEvento("botao", "longo");
  }

  // Slider: só vale depois de mexido e parado por 1,5 s
  int slider = analogRead(PIN_SLIDER);
  if (abs(slider - sliderRef) > SLIDER_ZONA_MORTA) {
    sliderRef = slider;
    sliderPendente = true;
    sliderMudouEm = agora;
    sliderNovoLimite = map(slider, 0, 4095, LIM_RUIDO_MIN, LIM_RUIDO_MAX);
    tela = TELA_RUIDO;
    interagiu();
  }

  // ---------- 4. Regras (estado travado) ----------
  travar();
  g.temp = temp;
  g.umid = umid;
  g.luz = luz;
  g.prox = prox;
  g.ruido = ruido;
  g.vibracao = vib;
  if (novaJanela) {
    g.somaRuido += ruido;
    g.nRuido++;
    if (nivelJanela > g.picoRuido) g.picoRuido = nivelJanela;
  }
  if (pedidoPerfilLocal != -1) {
    int novo = (g.cfg.perfil + 1) % NUM_PERFIS;
    aplicarPerfil(g.cfg, novo);
    g.cfgMudouNaPlaca = true;                     // a nuvem envia a config
    sliderPendente = false;
    pedidoPerfilLocal = -1;
    emitirEvento("perfil_placa", PERFIS[novo].id);
    tocar(WisdomSom::BEM_TE_VI, true);
  }
  if (sliderPendente) {
    g.cfg.limRuido = sliderNovoLimite;            // mostra na hora
    if (agora - sliderMudouEm >= SLIDER_ESTAVEL_MS) {
      sliderPendente = false;
      g.cfgMudouNaPlaca = true;                     // a nuvem envia a config
      char v[16];
      snprintf(v, sizeof(v), "%d", sliderNovoLimite);
      emitirEvento("limite_ruido_placa", v);
    }
  }

  const Config& c = g.cfg;
  bool tempOk  = isnan(temp) || (temp >= c.tempMin && temp <= c.tempMax);
  bool umidOk  = isnan(umid) || umid <= c.umidMax;
  bool luzOk   = !apdsOk || luz >= c.luzMin;
  bool ruidoOk = ruido <= c.limRuido;
  g.conforto = tempOk + umidOk + luzOk + ruidoOk;

  // Condições de alarme
  bool condRuido = false, condTemp = false;
  if (!ruidoOk) {
    if (!ruidoAltoDesde) ruidoAltoDesde = agora;
    condRuido = agora - ruidoAltoDesde >= TEMPO_ALARME_RUIDO_MS;
  } else {
    ruidoAltoDesde = 0;
  }
  if (!tempOk) {
    if (!tempForaDesde) tempForaDesde = agora;
    condTemp = agora - tempForaDesde >= TEMPO_ALARME_TEMP_MS;
  } else {
    tempForaDesde = 0;
  }
  if (violacao) violacaoAte = agora + DURACAO_VIOLACAO_MS;
  bool condViolacao = violacaoAte && (int32_t)(violacaoAte - agora) > 0;

  char v[48];
  if (condViolacao) {
    snprintf(v, sizeof(v), "%.2fg", vib);
    iniciarAlarme("violacao", v);
  } else if (condRuido) {
    snprintf(v, sizeof(v), "%.0f (lim %d)", ruido, c.limRuido);
    iniciarAlarme("ruido_alto", v);
  } else if (condTemp) {
    snprintf(v, sizeof(v), "%.1fC", temp);
    iniciarAlarme("temperatura", v);
  }

  if (g.alarmeAtivo) {
    if (condViolacao || condRuido || condTemp) {
      alarmeNormalDesde = 0;
    } else {
      if (!alarmeNormalDesde) alarmeNormalDesde = agora;
      if (agora - alarmeNormalDesde >= TEMPO_FIM_ALARME_MS) {
        emitirEvento("alarme_fim", g.alarmeTipo);
        g.alarmeAtivo = false;
        g.alarmeTipo[0] = 0;
        alarmeNormalDesde = 0;
        violacaoAte = 0;
      }
    }
  }

  // Reconhecimento: gesto, botão longo ou dashboard
  if (pedidoReconhecerLocal || g.pedidoReconhecer) {
    const char* origem = pedidoReconhecerLocal ? pedidoReconhecerLocal : "dashboard";
    if (g.alarmeAtivo && !g.alarmeReconhecido) {
      g.alarmeReconhecido = true;
      emitirEvento("reconhecimento", origem);
      tocar(WisdomSom::SILVO_BREVE, true);       // confirma e silencia
    }
    g.pedidoReconhecer = false;
    pedidoReconhecerLocal = nullptr;
  }

  g.nivel = g.alarmeAtivo ? NIVEL_ALARME : (g.conforto < 4 ? NIVEL_ATENCAO : NIVEL_NORMAL);

  if (g.novaMensagem) {
    g.novaMensagem = false;
    tela = TELA_MENSAGEM;
    interagiu();
  }
  int corRemota = (g.ledCor >= 0 && (int32_t)(g.ledAte - agora) > 0) ? g.ledCor : -1;
  g.tela = tela;
  Estado s = g;                                    // cópia para desenhar sem travar
  liberar();

  // ---------- 5. Saídas ----------
  if (corRemota >= 0) {
    acenderRGB(corRemota);
  } else if (s.alarmeAtivo) {
    bool pisca = !s.alarmeReconhecido && (agora / 300) % 2;
    acenderRGB(pisca ? COR_APAGADO : COR_VERMELHO);
  } else {
    acenderRGB(s.nivel == NIVEL_ATENCAO ? COR_AMARELO : COR_VERDE);
  }

  // Buzzer: repete o aviso enquanto o alarme não for reconhecido
  if (s.alarmeAtivo && !s.alarmeReconhecido && agora - ultimoBipAlarme >= BUZZER_REPETE_MS) {
    ultimoBipAlarme = agora;
    tocar(WisdomSom::DUPLO_SILVO_BREVE);
  }

  // Bargraph = ruído em relação ao limite (4 LEDs = acima do limite)
  float razao = s.ruido / max(1, s.cfg.limRuido);
  mostrarBargraph(razao < 0.25f ? 0 : razao < 0.5f ? 1 : razao < 0.75f ? 2 : razao <= 1.0f ? 3 : 4);

  if (telaLigada && !s.alarmeAtivo && agora - ultimaInteracao > TEMPO_TELA_LIGADA_MS) {
    telaLigada = false;
    oled.setPowerSave(1);                          // economiza o OLED
  }
  if (telaLigada && agora - tTela >= 200) {
    tTela = agora;
    desenharTela(s);
  }

  if (agora - tSerial >= 5000) {
    tSerial = agora;
    Serial.printf("temp:%.1f,umid:%.0f,luz:%d,luzBruta:%d,prox:%d,ruido:%.0f,lim:%d,vib:%.2f,conforto:%d,nivel:%s\n",
                  s.temp, s.umid, s.luz, luzBruta, s.prox, s.ruido, s.cfg.limRuido, s.vibracao, s.conforto,
                  NOMES_NIVEL[s.nivel]);
  }
}

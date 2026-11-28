/*
 * Nuvem: Wi-Fi + Firebase (Authentication e Realtime Database via API REST).
 * Roda em uma tarefa no núcleo 0. As chamadas HTTPS podem demorar,
 * mas não travam a interface local, que roda no núcleo 1.
 *
 * Estrutura no banco (devices/<DEVICE_ID>/):
 *   status/    lastSeen, firmware, rssi, ip, uptime
 *   latest/    últimas leituras e estado do alarme
 *   history/   leituras a cada 30 s (ts = horário do servidor)
 *   events/    alarmes, reconhecimentos, gestos, botão, conexão
 *   commands/  comandos do dashboard (estado: pendente/executado/erro)
 *   config/    perfil de uso e limites (vale a última alteração)
 */
#include "config.h"
#if HABILITAR_NUVEM

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <time.h>
#include "estado.h"
#include "nuvem.h"
#include "secrets.h"

static WiFiClientSecure clienteAuth;   // identitytoolkit.googleapis.com
static WiFiClientSecure clienteDb;     // <projeto>.firebaseio.com

static String idToken;
static uint32_t tokenValidoAte = 0;
static bool configCarregada = false;
static bool enviarConfigDashboard = false;
static String ultimoAlarmeId;

// Últimos comandos executados (evita repetir se a confirmação falhar)
static String executados[10];
static int idxExecutados = 0;

// ---------------------------------------------------------------
static int requisicao(WiFiClientSecure& cli, const char* metodo, const String& url,
                      const String& corpo, String* resposta = nullptr) {
  HTTPClient http;
  http.setTimeout(8000);
  http.setReuse(true);
  if (!http.begin(cli, url)) return -1;
  http.addHeader("Content-Type", "application/json");
  int code = http.sendRequest(metodo, corpo);
  if (resposta) *resposta = code > 0 ? http.getString() : String();
  http.end();
  if (code == 401) idToken = "";                  // token vencido: faz login de novo
  return code;
}

static String urlDb(const String& caminho, const char* extra = "") {
  return String(FIREBASE_DATABASE_URL) + "/devices/" + DEVICE_ID + caminho +
         ".json?auth=" + idToken + extra;
}

static int db(const char* metodo, const String& caminho, JsonDocument* corpo,
              String* resposta = nullptr, const char* extra = "") {
  String texto;
  if (corpo) serializeJson(*corpo, texto);
  return requisicao(clienteDb, metodo, urlDb(caminho, extra), texto, resposta);
}

static void marcarNuvem(bool ok) {
  travar();
  g.nuvemOk = ok;
  if (ok) g.ultimoEnvioMs = millis();
  liberar();
}

static float arred(float v, float casas = 10.0f) { return roundf(v * casas) / casas; }

// ---------------------------------------------------------------
static bool autenticar() {
  String url = String("https://identitytoolkit.googleapis.com/v1/accounts:signInWithPassword?key=") +
               FIREBASE_API_KEY;
  JsonDocument req;
  req["email"] = FIREBASE_USER_EMAIL;
  req["password"] = FIREBASE_USER_PASSWORD;
  req["returnSecureToken"] = true;
  String corpo, resp;
  serializeJson(req, corpo);
  int code = requisicao(clienteAuth, "POST", url, corpo, &resp);
  clienteAuth.stop();                             // libera memória do TLS
  if (code != 200) {
    Serial.printf("[nuvem] login falhou (%d): %s\n", code, resp.c_str());
    return false;
  }
  JsonDocument r;
  if (deserializeJson(r, resp)) return false;
  idToken = r["idToken"].as<String>();
  long exp = String(r["expiresIn"] | "3600").toInt();
  if (exp <= 0) exp = 3600;
  tokenValidoAte = millis() + (exp - 300) * 1000UL;    // renova 5 min antes
  Serial.println("[nuvem] autenticado");
  return true;
}

static bool enviarConfig(const char* origem) {
  travar();
  Config c = g.cfg;
  g.cfgMudouNaPlaca = false;
  liberar();
  JsonDocument d;
  d["perfil"] = PERFIS[c.perfil].id;
  d["tempMin"] = c.tempMin;
  d["tempMax"] = c.tempMax;
  d["umidMax"] = c.umidMax;
  d["luzMin"] = c.luzMin;
  d["limRuido"] = c.limRuido;
  d["origem"] = origem;
  d["atualizadoEm"][".sv"] = "timestamp";
  int code = db("PATCH", "/config", &d);
  if (code != 200 && strcmp(origem, "placa") == 0) {
    travar();
    g.cfgMudouNaPlaca = true;                     // tenta de novo depois
    liberar();
  }
  return code == 200;
}

// Ao conectar, a config do banco prevalece (é a última alteração salva)
static bool carregarConfig() {
  String resp;
  int code = db("GET", "/config", nullptr, &resp);
  if (code != 200) return false;
  JsonDocument d;
  if (deserializeJson(d, resp) || d.isNull()) return enviarConfig("padrao");
  travar();
  Config& c = g.cfg;
  bool mudouOffline = g.cfgMudouNaPlaca;
  int perfilBanco = perfilPorNome(d["perfil"] | "");
  if (!mudouOffline && perfilBanco >= 0) c.perfil = perfilBanco;
  c.tempMin = d["tempMin"] | c.tempMin;
  c.tempMax = d["tempMax"] | c.tempMax;
  c.umidMax = d["umidMax"] | c.umidMax;
  c.luzMin = d["luzMin"] | c.luzMin;
  if (!mudouOffline) c.limRuido = d["limRuido"] | c.limRuido;
  liberar();
  Serial.println("[nuvem] config carregada");
  if (mudouOffline) enviarConfig("placa");        // slider mexido sem rede vence
  return true;
}

// RF04: estado atual + sinal de vida (dashboard calcula online/offline)
static bool enviarEstado() {
  travar();
  Estado s = g;
  liberar();
  const char* niveis[] = {"normal", "atencao", "alarme"};
  JsonDocument d;
  JsonObject l = d["latest"].to<JsonObject>();
  l["temp"] = arred(s.temp);
  l["umid"] = arred(s.umid);
  l["luz"] = s.luz;
  l["prox"] = s.prox;
  l["ruido"] = (int)s.ruido;
  l["vibracao"] = arred(s.vibracao, 100);
  l["conforto"] = s.conforto;
  l["perfil"] = PERFIS[s.cfg.perfil].id;
  l["nivel"] = niveis[s.nivel];
  l["alarme"] = s.alarmeTipo;
  l["reconhecido"] = s.alarmeReconhecido;
  l["tela"] = s.tela;
  l["ts"][".sv"] = "timestamp";
  JsonObject st = d["status"].to<JsonObject>();
  st["lastSeen"][".sv"] = "timestamp";
  st["firmware"] = FW_VERSION;
  st["rssi"] = s.rssi;
  st["ip"] = s.ip;
  st["uptime"] = millis() / 1000;
  int code = db("PATCH", "", &d);
  marcarNuvem(code == 200);
  return code == 200;
}

// RF05: histórico com horário do servidor
static void enviarHistorico() {
  travar();
  float media = g.nRuido ? g.somaRuido / g.nRuido : g.ruido;
  float pico = g.picoRuido;
  g.somaRuido = 0;
  g.nRuido = 0;
  g.picoRuido = 0;
  Estado s = g;
  liberar();
  JsonDocument d;
  d["ts"][".sv"] = "timestamp";
  d["temp"] = arred(s.temp);
  d["umid"] = arred(s.umid);
  d["luz"] = s.luz;
  d["ruidoMedio"] = (int)media;
  d["ruidoPico"] = (int)pico;
  d["conforto"] = s.conforto;
  db("POST", "/history", &d);
}

// RF10: eventos ficam na fila enquanto não houver conexão
static void enviarEventos() {
  Evento e;
  while (xQueuePeek(filaEventos, &e, 0) == pdTRUE) {
    JsonDocument d;
    d["ts"][".sv"] = "timestamp";
    d["tipo"] = e.tipo;
    d["valor"] = e.valor;
    if (e.alarme) d["reconhecido"] = false;
    String resp;
    int code = db("POST", "/events", &d, &resp);
    if (code != 200) return;                      // tenta de novo na próxima volta
    xQueueReceive(filaEventos, &e, 0);

    if (e.alarme) {
      JsonDocument r;
      if (!deserializeJson(r, resp)) ultimoAlarmeId = r["name"].as<String>();
    } else if (strcmp(e.tipo, "reconhecimento") == 0 && ultimoAlarmeId.length()) {
      JsonDocument p;
      p["reconhecido"] = true;
      p["reconhecidoPor"] = e.valor;
      p["reconhecidoEm"][".sv"] = "timestamp";
      db("PATCH", "/events/" + ultimoAlarmeId, &p);
    }
  }
}

// ---------------------------------------------------------------
// RF08/RF09: comandos com confirmação
// ---------------------------------------------------------------
static bool jaExecutado(const String& id) {
  for (auto& x : executados) if (x == id) return true;
  return false;
}

static void executarComando(const String& id, JsonObject cmd) {
  String tipo = cmd["tipo"] | "";
  bool ok = true;
  String resultado;

  if (jaExecutado(id)) {
    resultado = "ja executado";
  } else {
    long long criado = cmd["criadoEm"] | 0LL;
    long long agoraMs = (long long)time(nullptr) * 1000LL;
    bool relogioOk = time(nullptr) > 1700000000;

    if (relogioOk && criado > 0 && agoraMs - criado > COMANDO_EXPIRA_MS) {
      ok = false;
      resultado = "expirado";
    } else if (tipo == "led") {
      String v = cmd["valor"] | "";
      if (v == "auto") {
        travar(); g.ledCor = -1; liberar();
        resultado = "led automatico";
      } else {
        int cor = corPorNome(v.c_str());
        if (cor < 0) { ok = false; resultado = "cor invalida"; }
        else {
          travar(); g.ledCor = cor; g.ledAte = millis() + DURACAO_LED_REMOTO_MS; liberar();
          resultado = "led " + v + " por 60 s";
        }
      }
    } else if (tipo == "mensagem") {
      String v = cmd["valor"] | "";
      travar();
      strlcpy(g.mensagem, v.c_str(), sizeof(g.mensagem));
      g.novaMensagem = true;
      liberar();
      resultado = "mensagem no OLED";
    } else if (tipo == "limite_ruido") {
      int v = cmd["valor"] | -1;
      if (v < LIM_RUIDO_MIN || v > LIM_RUIDO_MAX) { ok = false; resultado = "fora da faixa"; }
      else {
        travar(); g.cfg.limRuido = v; liberar();
        enviarConfigDashboard = true;
        emitirEvento("limite_ruido_dashboard", String(v).c_str());
        resultado = "limite de ruido = " + String(v);
      }
    } else if (tipo == "limite_temp") {
      float v = cmd["valor"] | -100.0f;
      travar();
      float tMin = g.cfg.tempMin;
      if (v > tMin && v < 45) g.cfg.tempMax = v;
      liberar();
      if (v <= tMin || v >= 45) { ok = false; resultado = "fora da faixa"; }
      else {
        enviarConfigDashboard = true;
        emitirEvento("limite_temp_dashboard", String(v, 1).c_str());
        resultado = "temp max = " + String(v, 1);
      }
    } else if (tipo == "perfil") {
      String v = cmd["valor"] | "";
      int p = perfilPorNome(v.c_str());
      if (p < 0) { ok = false; resultado = "perfil invalido"; }
      else {
        travar(); aplicarPerfil(g.cfg, p); liberar();
        enviarConfigDashboard = true;
        emitirEvento("perfil_dashboard", PERFIS[p].id);
        resultado = String("perfil ") + PERFIS[p].nome;
      }
    } else if (tipo == "reconhecer") {
      travar(); g.pedidoReconhecer = true; liberar();
      resultado = "reconhecimento enviado";
    } else {
      ok = false;
      resultado = "tipo desconhecido";
    }
    executados[idxExecutados] = id;
    idxExecutados = (idxExecutados + 1) % 10;
  }

  JsonDocument d;
  d["estado"] = ok ? "executado" : "erro";
  d["resultado"] = resultado;
  d["executadoEm"][".sv"] = "timestamp";
  int code = db("PATCH", "/commands/" + id, &d);
  Serial.printf("[cmd] %s %s -> %s (%d)\n", tipo.c_str(), id.c_str(), resultado.c_str(), code);
}

static void buscarComandos() {
  String resp;
  int code = db("GET", "/commands", nullptr, &resp, "&orderBy=%22estado%22&equalTo=%22pendente%22");
  if (code != 200) return;
  JsonDocument d;
  if (deserializeJson(d, resp) || d.isNull()) return;
  for (JsonPair p : d.as<JsonObject>()) {
    executarComando(String(p.key().c_str()), p.value().as<JsonObject>());
  }
}

// ---------------------------------------------------------------
static void tarefaNuvem(void*) {
  clienteAuth.setInsecure();   // ver README: limitação conhecida
  clienteDb.setInsecure();

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);

  // Diagnóstico: redes 2,4 GHz que a placa enxerga
  int n = WiFi.scanNetworks();
  Serial.printf("[wifi] %d redes encontradas (a placa so ve 2,4 GHz):\n", n);
  for (int i = 0; i < n; i++) {
    Serial.printf("[wifi]   %s (%d dBm)%s\n", WiFi.SSID(i).c_str(), WiFi.RSSI(i),
                  WiFi.SSID(i) == WIFI_SSID ? "  <- configurada" : "");
  }
  WiFi.scanDelete();
  Serial.printf("[wifi] conectando em '%s'...\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime("<-03>3", "pool.ntp.org", "time.google.com");   // horário de Brasília

  uint32_t tWifi = 0, tEstado = 0, tHist = 0, tCmd = 0;
  bool estavaConectado = false;

  for (;;) {
    uint32_t agora = millis();

    // RNF01: reconexão automática
    if (WiFi.status() != WL_CONNECTED) {
      if (estavaConectado) {
        estavaConectado = false;
        emitirEvento("conexao", "wifi perdido");
      }
      travar(); g.wifiOk = false; g.nuvemOk = false; liberar();
      if (agora - tWifi > 10000) {
        // status: 1 = rede nao encontrada, 4 = senha errada, 6 = desconectado
        Serial.printf("[wifi] sem conexao com '%s' (status %d), tentando de novo\n",
                      WIFI_SSID, (int)WiFi.status());
        tWifi = agora;
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      }
      vTaskDelay(pdMS_TO_TICKS(500));
      continue;
    }
    if (!estavaConectado) {
      estavaConectado = true;
      travar();
      g.wifiOk = true;
      strlcpy(g.ip, WiFi.localIP().toString().c_str(), sizeof(g.ip));
      liberar();
      emitirEvento("conexao", "wifi conectado");
    }
    travar(); g.rssi = WiFi.RSSI(); liberar();

    if (idToken.isEmpty() || (int32_t)(agora - tokenValidoAte) > 0) {
      if (!autenticar()) {
        marcarNuvem(false);
        // Espera 60 s antes de tentar de novo: tentativas seguidas com senha
        // errada fazem o Firebase bloquear o usuário (TOO_MANY_ATTEMPTS)
        vTaskDelay(pdMS_TO_TICKS(60000));
        continue;
      }
    }
    if (!configCarregada) configCarregada = carregarConfig();

    if (agora - tEstado >= INTERVALO_ESTADO_MS) { tEstado = agora; enviarEstado(); }
    if (agora - tHist >= INTERVALO_HISTORICO_MS) { tHist = agora; enviarHistorico(); }
    if (agora - tCmd >= INTERVALO_COMANDOS_MS) { tCmd = agora; buscarComandos(); }
    enviarEventos();

    travar(); bool mudouNaPlaca = g.cfgMudouNaPlaca; liberar();
    if (mudouNaPlaca) enviarConfig("placa");
    if (enviarConfigDashboard) { enviarConfigDashboard = false; enviarConfig("dashboard"); }

    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void nuvemIniciar() {
  xTaskCreatePinnedToCore(tarefaNuvem, "nuvem", 16384, nullptr, 1, nullptr, 0);
}

#endif  // HABILITAR_NUVEM

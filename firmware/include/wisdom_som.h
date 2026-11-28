// Buzzer passivo no D33 (conector RELAY SIGNAL) da BlackBoard Wisdom.
// Sons sintetizados por PWM (LEDC), sem bloquear o loop.
// Compatível com Arduino-ESP32 2.x e 3.x. Usar só no núcleo 1 (main.cpp).
#pragma once
#include <Arduino.h>
#include <esp_arduino_version.h>
#include "config.h"

namespace WisdomSom {
constexpr uint8_t PINO = PIN_BUZZER;   // D33 / RELAY SIGNAL
#if ESP_ARDUINO_VERSION_MAJOR < 3
constexpr uint8_t CANAL = 7; // reservar exclusivamente para o buzzer
#endif

enum Tipo : uint8_t {
  SILVO_BREVE = 1, DUPLO_SILVO_BREVE, SILVO_LONGO,
  BEM_TE_VI, PAPA_CAPIM, GALO_DE_CAMPINA
};
// Frequencia inicial, final (Hz), duracao (ms).
// Frequencia zero representa silencio; interpolacao gera glissandos.
struct Nota { uint16_t inicial, final, ms; };
const Nota breve[] = {{2800,2800,120}};
const Nota duplo[] = {{2800,2800,120},{0,0,110},{2800,2800,120}};
const Nota longo[] = {{2800,2800,850}};
const Nota bemtevi[] = {
  {2100,2900,150},{0,0,55},{3100,2700,110},{0,0,45},
  {2600,3900,110},{3900,2200,180}
};
const Nota papacapim[] = {
  {3300,4800,65},{0,0,35},{4500,2900,75},{0,0,50},
  {2800,4300,85},{0,0,30},{4300,3400,60},{0,0,40},
  {3500,4900,65},{4900,3000,100}
};
const Nota galocampina[] = {
  {1900,3200,140},{3200,2400,95},{0,0,70},
  {2300,3700,130},{3700,2900,100},{0,0,65},
  {2700,4100,100},{4100,2100,170}
};
struct Sequencia { const Nota* notas; size_t total; };
template<size_t N> Sequencia seq(const Nota (&n)[N]) { return {n,N}; }
static Sequencia atual = {nullptr,0};
static size_t indice = 0;
static uint32_t inicio = 0;
static uint32_t ultimaFreq = 0;
static bool pronto = false;
static bool ocupado = false;

inline void frequencia(uint32_t hz) {
  if (hz == ultimaFreq) return;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PINO,hz);
#else
  ledcWriteTone(CANAL,hz);
#endif
  ultimaFreq = hz;
}

inline bool iniciar() {
  if (pronto) return true;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcAttach(PINO,2800,10)) return false;
  ledcWriteTone(PINO,0);
#else
  if (ledcSetup(CANAL,2800,10) == 0) return false;
  ledcAttachPin(PINO,CANAL);
  ledcWriteTone(CANAL,0);
#endif
  pronto = true;
  return true;
}

inline bool emReproducao() { return ocupado; }
inline void parar() {
  if (pronto) frequencia(0);
  ocupado = false;
}

// Retorna false se ocupado, nao inicializado ou tipo invalido.
// Uma nova solicitacao nao interrompe o som em andamento.
inline bool emitir(Tipo tipo) {
  if (!pronto || ocupado) return false;
  switch (tipo) {
    case SILVO_BREVE:       atual = seq(breve); break;
    case DUPLO_SILVO_BREVE: atual = seq(duplo); break;
    case SILVO_LONGO:       atual = seq(longo); break;
    case BEM_TE_VI:         atual = seq(bemtevi); break;
    case PAPA_CAPIM:        atual = seq(papacapim); break;
    case GALO_DE_CAMPINA:   atual = seq(galocampina); break;
    default: return false;
  }
  indice = 0;
  inicio = millis();
  ocupado = true;
  frequencia(atual.notas[0].inicial);
  return true;
}

// Chamar em cada iteracao de loop(), idealmente a cada 2-5 ms.
inline void atualizar() {
  if (!ocupado) return;
  uint32_t decorrido = millis() - inicio;
  while (decorrido >= atual.notas[indice].ms) {
    inicio += atual.notas[indice].ms;
    decorrido -= atual.notas[indice].ms;
    if (++indice >= atual.total) { parar(); return; }
  }
  const Nota& n = atual.notas[indice];
  int32_t delta = int32_t(n.final) - int32_t(n.inicial);
  uint32_t hz = uint32_t(int32_t(n.inicial) +
      delta * int32_t(decorrido) / int32_t(n.ms));
  // Quantizacao de 20 Hz para evitar reconfiguracoes excessivas.
  frequencia(hz ? ((hz + 10) / 20) * 20 : 0);
}
} // namespace WisdomSom

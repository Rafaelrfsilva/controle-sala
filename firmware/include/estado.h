// Estado compartilhado entre a interface local (núcleo 1) e a nuvem (núcleo 0).
// Todo acesso a "g" deve ficar entre travar() e liberar().
#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include "config.h"

enum Nivel : uint8_t { NIVEL_NORMAL, NIVEL_ATENCAO, NIVEL_ALARME };

// Perfil de uso: cada ambiente tem limites de conforto diferentes
struct PerfilUso {
  const char* id;      // usado no banco e nos comandos
  const char* nome;    // mostrado no OLED
  float tempMin, tempMax, umidMax;
  int luzMin, limRuido;
};
constexpr int NUM_PERFIS = 3;
extern const PerfilUso PERFIS[NUM_PERFIS];

struct Config {
  int   perfil  = PADRAO_PERFIL;
  float tempMin = PADRAO_TEMP_MIN;
  float tempMax = PADRAO_TEMP_MAX;
  float umidMax = PADRAO_UMID_MAX;
  int   luzMin  = PADRAO_LUZ_MIN;
  int   limRuido = PADRAO_LIM_RUIDO;
};

struct Estado {
  // Leituras
  float temp = NAN, umid = NAN;
  int   luz = 0, prox = 0;
  float ruido = 0;        // nível relativo (sem unidade, NÃO é dB)
  float vibracao = 0;     // variação de aceleração em g
  int   conforto = 0;     // 0..4 condições OK
  Nivel nivel = NIVEL_NORMAL;

  // Alarme
  bool alarmeAtivo = false;
  bool alarmeReconhecido = false;
  char alarmeTipo[20] = "";

  // Acumuladores do histórico (zerados a cada envio)
  float somaRuido = 0;
  uint32_t nRuido = 0;
  float picoRuido = 0;

  // Parâmetros de operação
  Config cfg;
  bool cfgMudouNaPlaca = false;

  // Comandos vindos do dashboard
  char mensagem[64] = "";
  bool novaMensagem = false;
  int  ledCor = -1;           // -1 = automático
  uint32_t ledAte = 0;
  bool pedidoReconhecer = false;

  // Conectividade
  bool wifiOk = false, nuvemOk = false;
  int  rssi = 0;
  char ip[16] = "";
  uint32_t ultimoEnvioMs = 0;

  int tela = 0;
};

struct Evento {
  char tipo[24];
  char valor[48];
  bool alarme;
};

extern Estado g;
extern SemaphoreHandle_t gMutex;
extern QueueHandle_t filaEventos;

inline void travar()  { xSemaphoreTake(gMutex, portMAX_DELAY); }
inline void liberar() { xSemaphoreGive(gMutex); }

// Coloca um evento na fila (enviado à nuvem quando houver conexão)
void emitirEvento(const char* tipo, const char* valor, bool alarme = false);

// Converte "vermelho", "verde"... no índice da cor (-2 se inválida)
int corPorNome(const char* nome);

// Converte "estudos", "academia", "social" no índice do perfil (-1 se inválido)
int perfilPorNome(const char* id);

// Copia os limites do perfil para a configuração
void aplicarPerfil(Config& c, int perfil);

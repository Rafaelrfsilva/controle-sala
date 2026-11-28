// Configurações fixas do firmware: pinos, tempos e valores padrão.
#pragma once

#define FW_VERSION "1.0.0"

// 1 = usa Wi-Fi + Firebase (Sprint 2 em diante)
// 0 = placa funciona sozinha, sem rede (Sprint 1)
#ifndef HABILITAR_NUVEM
#define HABILITAR_NUVEM 1
#endif

// ===== Pinos da BlackBoard Wisdom (diagrama oficial da RoboCore) =====
#define PIN_SDA     21
#define PIN_SCL     22
#define PIN_MIC     36   // VP - sensor de som (analógico)
#define PIN_SLIDER  39   // VN - potenciômetro deslizante
#define PIN_BOTAO   27
#define PIN_RGB_R   19
#define PIN_RGB_G   23
#define PIN_RGB_B   18
#define PIN_BAR_25  13
#define PIN_BAR_50  4
#define PIN_BAR_75  16
#define PIN_BAR_100 17
#define PIN_BUZZER  33   // conector RELAY SIGNAL (D33) - buzzer passivo

// Ajuste se o hardware se comportar ao contrário
#define BOTAO_ATIVO_LOW true    // botão lê LOW quando apertado (com INPUT_PULLUP)
#define RGB_ATIVO_LOW   false   // true se o LED RGB acender invertido

// ===== Interface local =====
#define TEMPO_TOQUE_LONGO_MS   800     // botão segurado = reconhecer alarme
#define TEMPO_TELA_LIGADA_MS   60000   // OLED apaga após 1 min sem interação
#define LIMIAR_PROXIMIDADE     60      // 0..255 - acima disso alguém está perto
#define SLIDER_ZONA_MORTA      150     // 0..4095 - evita ruído do slider
#define SLIDER_ESTAVEL_MS      1500    // tempo parado para confirmar novo limite

// ===== Buzzer =====
#define HABILITAR_BUZZER   1       // 0 = alarmes silenciosos
#define BUZZER_REPETE_MS   10000   // repete o aviso enquanto o alarme não for reconhecido

// ===== Alarmes =====
#define TEMPO_ALARME_RUIDO_MS  10000    // ruído acima do limite por 10 s
#define TEMPO_ALARME_TEMP_MS   10000   // temperatura fora da faixa por 10 s
#define TEMPO_FIM_ALARME_MS    10000   // condição normal por 10 s encerra o alarme
#define LIMIAR_VIOLACAO_G      0.35f   // variação brusca de aceleração (g)
#define DURACAO_VIOLACAO_MS    30000
#define DURACAO_LED_REMOTO_MS  60000   // cor definida pelo dashboard vale 1 min

// ===== Limites padrão = perfil "Sala de estudos" =====
// Os três perfis (estudos, academia, área social) ficam em main.cpp (PERFIS).
#define PADRAO_PERFIL     0
#define PADRAO_TEMP_MIN   20.0f
#define PADRAO_TEMP_MAX   25.0f
#define PADRAO_UMID_MAX   65.0f
#define PADRAO_LUZ_MIN    300
#define PADRAO_LIM_RUIDO  300
#define LIM_RUIDO_MIN     50       // faixa do slider e do comando remoto
#define LIM_RUIDO_MAX     2000

// ===== Nuvem =====
#define INTERVALO_ESTADO_MS     5000    // RF04: estado atual a cada 5 s
#define INTERVALO_HISTORICO_MS  30000   // RF05: histórico a cada 30 s (ver docs)
#define INTERVALO_COMANDOS_MS   2000    // busca de comandos pendentes
#define COMANDO_EXPIRA_MS       600000  // comando com mais de 10 min é descartado

# Changelog

Formato baseado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/) e [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [Não lançado]

## [1.0.0] - 2026-11-28
### Adicionado
- Comandos do dashboard: perfil de uso, cor do LED, mensagem no OLED, limite de ruído, temperatura máxima e reconhecer alarme, com confirmação (estado, resultado e latência).
- Alarme sinalizado no dashboard e registrado como evento com reconhecimento.
- Buzzer no D33 (conector RELAY SIGNAL): som por tipo de alarme, repetição a cada 10 s até o reconhecimento.
- Diagnóstico de Wi-Fi no monitor serial (redes visíveis e status da conexão).
- Fila de eventos sem rede e reenvio; exportação CSV.
### Limitações conhecidas
- A rede Wi-Fi da instituição não aceitou o ESP32 (status 6); testes de nuvem feitos com hotspot 2,4 GHz.
- TLS sem validação de certificado (setInsecure).
- Histórico não é armazenado na placa quando está sem rede.

## [0.4.0] - 2026-11-28
### Adicionado
- Dashboard web com login, valores em tempo real, perfil e indicador online/offline.
- Gráficos de temperatura/umidade, luz e ruído com filtro de 15 min a 7 dias.
- Lista de eventos e de comandos.

## [0.3.0] - 2026-11-28
### Adicionado
- Wi-Fi com reconexão automática em tarefa própria (núcleo 0).
- Login da placa no Firebase Authentication com renovação do token.
- Estado a cada 5 s, histórico a cada 30 s e eventos com horário do servidor.
- Regras do Realtime Database com autenticação, lista de acesso (acl) e validação de comandos e perfis.

## [0.2.1] - 2026-11-28
### Corrigido
- Firmware da v0.2.0 não compilava: a nuvem estava habilitada sem o módulo `nuvem.cpp`. Desabilitada até a v0.3.0.

## [0.2.0] - 2026-11-28
### Adicionado
- Leitura de HTU21D, APDS-9960 (luz, proximidade, gestos), MMA8452Q e microfone.
- Perfis de uso: sala de estudos, academia e área social, cada um com seus limites.
- Índice de conforto, LED RGB por estado e bargraph do ruído.
- 7 telas no OLED com navegação por botão e gestos; tela acorda por proximidade.
- Ajuste do limite de ruído pelo slider.
- Alarmes de ruído, temperatura e violação, com reconhecimento local.
### Corrigido
- Biblioteca do acelerômetro instalada pelo GitHub.
- Sensor de luz preso no modo de gestos (limiar de saída GEXTH).
- Ordem do bargraph (verde para vermelho).

## [0.1.0] - 2026-11-28
### Adicionado
- Especificação com ideação, escopo, funcionalidades e critérios de aceite (`docs/especificacao.md`).
- Arquitetura, modelo de dados e regras de acesso planejadas.
- Estrutura do repositório, `.gitignore` e `secrets.example.h`.

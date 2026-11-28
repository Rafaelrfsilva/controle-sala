# Changelog

Formato baseado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/) e [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [Não lançado]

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

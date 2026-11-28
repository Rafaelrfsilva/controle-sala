# Roteiro de versões e Git

Guia interno da dupla para entregar de forma incremental, como pede a especificação. **Integrante A** cuida mais do firmware, e **Integrante B** do Firebase, do dashboard e da documentação. Os dois precisam ter commits.

Os textos de CHANGELOG abaixo são sugestões: ajustem ao que realmente funcionou e registrem o que ficou pendente.

## Preparação (uma vez)

```bash
git init
git branch -M main
git remote add origin https://github.com/USUARIO/monitor-conforto.git
git config user.name "Seu Nome"
git config user.email "seu@email"
```

Adicionem o professor como colaborador no GitHub (Settings → Collaborators).

---

## Sprint 0 – Concepção → v0.1.0 (60 min)

Arquivos: `README.md`, `CHANGELOG.md`, `.gitignore`, `docs/especificacao.md`, `firmware/include/secrets.example.h`.

```bash
git add .gitignore README.md
git commit -m "chore: estrutura inicial do repositório"
git add docs/especificacao.md
git commit -m "docs: especificação com ideação, escopo e critérios de aceite"
git add CHANGELOG.md firmware/include/secrets.example.h
git commit -m "docs: changelog e modelo de credenciais"
git push -u origin main
git tag -a v0.1.0 -m "Sprint 0: concepção e especificação"
git push origin v0.1.0
```

No GitHub: **Releases → Draft a new release →** escolham a tag `v0.1.0` e colem o trecho do CHANGELOG. **Mostrem o escopo ao professor antes de seguir.**

---

## Sprint 1 – Dispositivo e interface local → v0.2.0 (75 min)

```bash
git switch -c feature/interface-local
```

1. Em `firmware/include/config.h`, troquem para `#define HABILITAR_NUVEM 0`.
2. Commitem **sem** `src/nuvem.cpp` e `include/nuvem.h`, que só entram na Sprint 2:

```bash
git add firmware/platformio.ini firmware/include/config.h firmware/include/estado.h
git commit -m "feat(firmware): pinos, configurações e estado compartilhado"
git add firmware/src/main.cpp
git commit -m "feat(firmware): sensores, telas no OLED, gestos, botão e alarmes locais"
```

Testem T01 a T10 de `docs/testes.md`. Correções viram commits `fix: ...`. Depois, adicionem ao CHANGELOG, acima da 0.1.0:

```markdown
## [0.2.0] - 2026-11-28
### Adicionado
- Leitura de HTU21D, APDS-9960 (luz, proximidade, gestos), MMA8452Q e microfone.
- Índice de conforto, LED RGB por estado e bargraph do ruído.
- 7 telas no OLED com navegação por botão e gestos; tela acorda por proximidade.
- Perfis de uso: sala de estudos, academia e área social, cada um com seus limites.
- Ajuste do limite de ruído pelo slider.
- Alarmes de ruído, temperatura e violação, com reconhecimento local.
```

```bash
git add CHANGELOG.md docs/testes.md
git commit -m "docs: changelog e testes da v0.2.0"
git switch main
git merge --no-ff feature/interface-local -m "merge: interface local"
git push
git tag -a v0.2.0 -m "Sprint 1: dispositivo e interface local"
git push origin v0.2.0
```

---

## Sprint 2 – Conectividade e dados → v0.3.0 (75 min)

```bash
git switch -c feature/firebase
```

1. Configurem o Firebase (README, passo 1) e criem `firmware/include/secrets.h`. **Não** façam commit desse arquivo; o `.gitignore` já o bloqueia.
2. Voltem para `#define HABILITAR_NUVEM 1`.

```bash
git add firebase/database.rules.json firebase.json
git commit -m "feat(firebase): regras de acesso com autenticação e acl"
git add firmware/include/nuvem.h firmware/src/nuvem.cpp firmware/include/config.h
git commit -m "feat(firmware): wi-fi, reconexão, login e envio ao Firebase"
```

Testem T11, T12 e T21, e confiram que `git status` **não** lista o `secrets.h`. Adicionem ao CHANGELOG:

```markdown
## [0.3.0] - 2026-11-28
### Adicionado
- Wi-Fi com reconexão automática e tarefa de rede no núcleo 0.
- Login da placa no Firebase Authentication (e-mail/senha) com renovação do token.
- Estado atual a cada 5 s, histórico a cada 30 s e eventos com horário do servidor.
- Regras do Realtime Database com autenticação e lista de acesso por dispositivo.
```

Fechem a sprint com merge e a tag `v0.3.0` ("Sprint 2: conectividade e dados").

---

## Sprint 3 – Dashboard de monitoramento → v0.4.0 (60 min)

```bash
git switch -c feature/dashboard
git add dashboard/index.html dashboard/style.css dashboard/firebase-config.example.js
git commit -m "feat(dashboard): login e layout"
git add dashboard/app.js
git commit -m "feat(dashboard): tempo real, online/offline e gráficos com filtro"
```

Se quiserem commits mais granulares, façam os gráficos num commit separado. Testem T13, T14, T23 e T24. Adicionem ao CHANGELOG:

```markdown
## [0.4.0] - 2026-11-28
### Adicionado
- Dashboard web com login, valores em tempo real e indicador online/offline.
- Gráficos de temperatura/umidade, luz e ruído com filtro de 15 min a 7 dias.
- Lista de eventos.
```

Fechem com a tag `v0.4.0` ("Sprint 3: dashboard de monitoramento").

---

## Sprint 4 – Comandos, alarmes e fechamento → v1.0.0 (90 min)

```bash
git switch -c feature/comandos
```

Commits sugeridos:
- `feat(dashboard): comandos com confirmação e latência`
- `feat(dashboard): faixa de alarme e exportação CSV`
- `test: tabela de testes preenchida`
- `docs: README com instalação, limitações e uso de IA`

Testem T15 a T27, preencham a tabela e salvem prints em `docs/img/`. Adicionem ao CHANGELOG:

```markdown
## [1.0.0] - 2026-11-28
### Adicionado
- Comandos do dashboard: cor do LED, mensagem no OLED, limite de ruído, temperatura máxima e reconhecer alarme.
- Confirmação de execução com estado, resultado e latência.
- Alarme sinalizado nas duas interfaces e registrado como evento com reconhecimento.
- Fila de eventos sem rede e reenvio; exportação CSV.
### Limitações conhecidas
- TLS sem validação de certificado (setInsecure).
- Histórico não é armazenado offline.
```

```bash
git switch main
git merge --no-ff feature/comandos -m "merge: comandos e fechamento"
git push
git tag -a v1.0.0 -m "Sprint 4: comandos, alarmes e fechamento"
git push origin v1.0.0
```

Criem a release `v1.0.0` e postem no Classroom o link do repositório, o link da release e o link do vídeo (3 a 5 min).

## Correções

Um bug encontrado depois de uma tag vira uma versão PATCH: corrijam em `fix/...`, façam o merge e criem `v0.2.1`, por exemplo. **Nunca movam nem apaguem uma tag publicada.**

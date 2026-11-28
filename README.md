# Monitor de Conforto da Sala

Solução IoT com a **RoboCore BlackBoard Wisdom (ESP32)** que mede o conforto de uma sala de aula: temperatura, umidade, luz e ruído. Ela sinaliza alarmes localmente e envia tudo ao **Firebase**, onde um **dashboard web** mostra os dados em tempo real, o histórico e os eventos, e envia comandos de volta à placa.

- Especificação: [`docs/especificacao.md`](docs/especificacao.md)
- Testes: [`docs/testes.md`](docs/testes.md)
- Histórico de versões: [`CHANGELOG.md`](CHANGELOG.md)

## Estrutura

```
├── README.md
├── CHANGELOG.md
├── firebase.json            regras + hosting (Firebase CLI)
├── docs/                    especificação, testes, roteiro de versões, imagens
├── firmware/                projeto PlatformIO
│   ├── platformio.ini
│   ├── include/             config.h, estado.h, nuvem.h, secrets.example.h
│   └── src/                 main.cpp (local) e nuvem.cpp (Firebase)
├── dashboard/               index.html, app.js, style.css, firebase-config.example.js
└── firebase/                database.rules.json
```

## Instalação e configuração

### 1. Firebase

1. Crie um projeto em <https://console.firebase.google.com> (plano Spark, gratuito).
2. **Authentication → Método de login →** ative **E-mail/senha**.
3. **Authentication → Users →** crie dois usuários: um para a placa (ex.: `placa@seudominio.com`) e um para vocês (dashboard). Anote o **UID** de cada um.
4. **Realtime Database →** crie o banco no **modo bloqueado** (nunca no modo de teste).
5. **Regras →** cole o conteúdo de `firebase/database.rules.json` e publique.
6. **Dados →** crie à mão o controle de acesso (troque pelos UIDs reais):
   ```json
   { "acl": { "wisdom-01": { "UID_DA_PLACA": "placa", "UID_DO_ALUNO": "dashboard" } } }
   ```
   Para isso, clique no `+` da raiz, crie `acl` → `wisdom-01` → um filho por UID.
7. **Configurações do projeto → Geral → Seus apps →** adicione um app **Web** e copie o `firebaseConfig`.

### 2. Firmware (PlatformIO)

1. Instale o VS Code, a extensão **PlatformIO IDE** e o driver USB **CP2102**.
2. Copie `firmware/include/secrets.example.h` para `firmware/include/secrets.h` e preencha o Wi-Fi (2,4 GHz), a chave de API da Web, a URL do banco e o e-mail e a senha do usuário da placa.
3. Abra a pasta `firmware/` no VS Code e grave a placa:
   ```
   pio run -t upload -t monitor
   ```
4. Ao ligar, a placa fica **azul** por 3 s, calibrando o silêncio. Mantenha a sala quieta nesse momento.

Para ajustar o comportamento sem mexer na lógica, use `firmware/include/config.h`: pinos, tempos, limites padrão, polaridade do botão e do RGB.

### 3. Dashboard

1. Copie `dashboard/firebase-config.example.js` para `dashboard/firebase-config.js` e cole o `firebaseConfig`.
2. Rode um servidor local na pasta `dashboard/`. Abrir o arquivo direto não funciona, porque os módulos ES precisam de HTTP:
   ```
   cd dashboard
   python -m http.server 8080
   ```
   Depois, abra <http://localhost:8080> e entre com o usuário do dashboard.
3. (Opcional) Para publicar no Firebase Hosting:
   ```
   npm install -g firebase-tools
   firebase login
   firebase use --add          (escolha o projeto)
   firebase deploy --only hosting,database
   ```

## Uso

| Na placa | Ação |
|---|---|
| Toque curto no botão / gesto para a direita | Próxima tela |
| Gesto para a esquerda | Tela anterior |
| Gesto para baixo | Volta ao Resumo |
| Gesto para cima / segurar o botão | Reconhece o alarme |
| Aproximar a mão | Acende o OLED |
| Slider | Ajusta o limite de ruído |
| Tela **Perfil** + segurar o botão | Troca o perfil de uso (estudos → academia → área social) |

- **LED RGB:** verde = conforto 4/4, amarelo = alguma condição fora, vermelho = alarme (pisca até ser reconhecido).
- **Bargraph:** ruído em relação ao limite (4 LEDs = acima do limite).
- **Perfis de uso:** sala de estudos (20–25 °C, ruído 300), academia (18–24 °C, ruído 1200) e área social (20–27 °C, ruído 800). Cada perfil define todos os limites, que depois podem ser ajustados pelo slider ou pelo dashboard.
- **Alarmes:** ruído acima do limite por 5 s, temperatura fora da faixa por 10 s, ou placa sacudida/derrubada.

No dashboard há valores em tempo real, indicador online/offline, alarme em destaque e comandos (cor do LED, mensagem no OLED, limite de ruído, temperatura máxima e reconhecer alarme), cada um com estado, resultado e latência. Também há eventos, gráficos de temperatura/umidade, luz e ruído com filtro de período, e exportação em CSV.

## Limitações conhecidas

- O ruído é um **nível relativo**, sem calibração em dB.
- A luminosidade em lux é aproximada (fórmula da biblioteca do APDS-9960).
- A conexão HTTPS usa `setInsecure()`, ou seja, não valida o certificado do servidor. O tráfego é cifrado, mas não está protegido contra um intermediário malicioso. Melhoria futura: embutir o certificado raiz do Google.
- O histórico não é gravado enquanto a placa está sem internet. Só os eventos ficam numa fila (até 30).
- O Wi-Fi é configurado no `secrets.h` e exige regravar o firmware para mudar.
- O dashboard mostra uma placa por vez (`DEVICE_ID`).

## Autores

- Carlos Rocha - [caor@cesar.school](mailto:caor@cesar.school)
- Nathalia Albuquerque - [nfa3@cesar.school](mailto:nfa3@cesar.school)
- Douglaas Santos - [das7@cesar.school](mailto:das7@cesar.school)
- Wendel Maciel - [fwlm@cesar.school](mailto:fwlm@cesar.school)
- Juracy Alexandre - [jadj@cesar.school](mailto:jadj@cesar.school)
- Rafael Rodrigues - [rrfs@cesar.school](mailto:rrfs@cesar.school)

## Uso de IA generativa

Usamos o assistente **Claude (Anthropic)** para:

- comparar ideias de projeto e organizar a matriz de pontuação;
- levantar o mapa de pinos da BlackBoard Wisdom;
- gerar a primeira versão do firmware, do dashboard, das regras do Firebase e da documentação.

Todo o conteúdo foi revisado, testado na placa e ajustado pela dupla (ver `docs/testes.md`). A dupla responde pela entrega e sabe explicar cada parte.

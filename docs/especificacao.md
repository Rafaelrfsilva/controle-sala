# Monitor de Conforto da Sala

Equipe: Carlos Rocha, Nathalia Albuquerque, Douglaas Santos, Wendel Maciel, Juracy Alexandre, Rafael Rodrigues | Data: 28/11/2026 | Versão do documento: 1.0

## 1. Descrição

**Contexto.** Em salas de aula e laboratórios, calor, umidade, pouca luz e barulho atrapalham a concentração, mas ninguém mede essas condições. O professor só percebe o problema quando a turma já está dispersa.

**Usuário-alvo.** O professor ou monitor responsável pela sala (usuário local, ao lado da placa) e a coordenação ou o próprio professor acompanhando de longe (usuário remoto, pelo dashboard).

**Problema.** Não existe um indicador objetivo e visível do conforto da sala, nem registro histórico para justificar ações (ligar o ar, trocar lâmpadas, mudar a turma de sala). Também não há aviso quando o equipamento é mexido ou derrubado.

**Solução proposta.** A BlackBoard Wisdom fica no ambiente, mede temperatura, umidade, luz e ruído e mostra um índice de conforto de 0 a 4. Um LED RGB indica normal, atenção ou alarme, e o OLED permite navegar por telas usando gestos ou o botão. Os dados vão para o Firebase, e um dashboard web mostra os valores em tempo real, o histórico e os alarmes. O dashboard também envia comandos à placa: cor do LED, mensagem no OLED, limites e reconhecimento de alarme.

## 2. Ideação

Ideias consideradas (geradas pela dupla, com apoio de IA, ver README):

| # | Ideia | Valor | Viabilidade em 6 h | Uso do hardware | Total |
|---|---|---|---|---|---|
| 1 | Monitor de ambiente de foco (temperatura, umidade, luz, som) | 4 | 5 | 3 | 12 |
| 2 | Pomodoro inteligente (slider, botão, bargraph, acelerômetro) | 3 | 5 | 2 | 10 |
| 3 | Semáforo de ruído para o time | 4 | 5 | 2 | 11 |
| 4 | Controle de apresentação por gestos via Bluetooth | 3 | 2 | 1 | 6 |
| 5 | Alarme antifurto de notebook (acelerômetro, IR) | 3 | 4 | 2 | 9 |
| 6 | Monitor de pipeline de CI/CD | 2 | 3 | 1 | 6 |
| **7** | **Monitor de conforto da sala (1 + 3 + 5 combinadas)** | **5** | **4** | **5** | **14** |

**Justificativa da escolha.** A ideia 7 junta as três melhores pontuações em um único problema coerente: o conforto da sala. Ela usa todos os sensores e atuadores obrigatórios com função real (seção 5) e é viável no tempo, porque reaproveita os protótipos das ideias 1 e 3. As ideias 4 e 6 dependem de integrações externas (Bluetooth HID, API do GitHub) que tomam tempo sem usar bem a placa.

## 3. O que a solução faz

- Mede temperatura, umidade, luminosidade, nível relativo de ruído, proximidade, gestos e vibração.
- Tem três **perfis de uso**, cada um com seus limites de conforto: **sala de estudos**, **academia** e **área social**. O perfil é escolhido na placa ou no dashboard.
- Calcula um índice de conforto (0 a 4) e indica o estado no LED RGB e o nível de ruído no bargraph.
- Oferece 7 telas no OLED (Resumo, Ambiente, Ruído, Alarme, Conexão, Perfil, Mensagem), navegáveis por gesto ou botão.
- Detecta três alarmes (ruído alto prolongado, temperatura fora da faixa, violação/queda da placa) e permite reconhecê-los por gesto, botão ou dashboard.
- Permite ajustar o limite de ruído na placa (slider) e no dashboard.
- Envia o estado atual a cada 5 s, grava histórico a cada 30 s e registra eventos no Firebase.
- Mostra no dashboard tempo real, online/offline, gráficos com filtro de período, eventos e comandos com confirmação.
- Continua funcionando localmente sem internet e reconecta sozinha.

## 4. O que a solução não faz

- Não mede ruído em decibéis: o valor é relativo e não foi calibrado com um decibelímetro.
- Não aciona ar-condicionado, lâmpadas ou outras cargas (relé e servo ficam como melhoria futura).
- Não guarda histórico na placa quando está sem internet: só os eventos ficam numa fila (até 30).
- Não suporta várias placas no mesmo dashboard (o modelo de dados permite, a interface não).
- Não envia notificação por e-mail ou Telegram.

## 5. Funcionalidades

| ID | Funcionalidade | Prioridade | Sensores/atuadores | Versão | Critério de aceite |
|---|---|---|---|---|---|
| F01 | Leitura de temperatura e umidade | Obrigatória | HTU21D | v0.2.0 | Valores aparecem na tela Ambiente e mudam ao soprar ar quente no sensor |
| F02 | Leitura de luminosidade | Obrigatória | APDS-9960 (cor) | v0.2.0 | Ao cobrir o sensor, a luz cai abaixo do limite e o item fica "X" na tela Ambiente |
| F03 | Nível relativo de ruído com calibração do silêncio | Obrigatória | Microfone | v0.2.0 | Em silêncio o nível fica perto de 0; ao bater palmas sobe acima do limite |
| F04 | Índice de conforto e estado no LED RGB | Obrigatória | LED RGB | v0.2.0 | 4/4 = verde, menos de 4 = amarelo, alarme = vermelho |
| F05 | Nível de ruído no bargraph | Obrigatória | Bargraph | v0.2.0 | 3 LEDs acesos no limite, 4 LEDs acima do limite |
| F06 | Navegação entre 7 telas | Obrigatória | Botão, gestos, OLED | v0.2.0 | Toque curto ou gesto para a direita avança uma tela; gesto para a esquerda volta |
| F07 | Tela acorda com aproximação | Obrigatória | Proximidade, OLED | v0.2.0 | Com a tela apagada (1 min sem uso), aproximar a mão acende o OLED |
| F08 | Ajuste do limite de ruído na placa | Obrigatória | Slider, OLED | v0.2.0 | Mover o slider muda o limite na tela Ruído; após 1,5 s parado vira evento e vai à nuvem |
| F09 | Alarme de violação (placa mexida ou derrubada) | Obrigatória | Acelerômetro | v0.2.0 | Sacudir a placa ativa o alarme "violacao" e o LED vermelho pisca |
| F10 | Alarmes de ruído (5 s) e temperatura (10 s) | Obrigatória | Microfone, HTU21D | v0.2.0 | Ruído acima do limite por 5 s ativa "ruido_alto" no OLED e no LED |
| F11 | Reconhecimento de alarme local | Obrigatória | Gesto para cima, botão longo | v0.2.0 | Após o gesto, o LED para de piscar e a tela mostra "Reconhecido" |
| F12 | Wi-Fi com reconexão, login e horário | Obrigatória | ESP32 | v0.3.0 | Desligar o roteador: tela Conexão mostra "sem"; ao religar, volta a enviar em até 30 s |
| F13 | Estado atual a cada 5 s e histórico a cada 30 s | Obrigatória | Firebase | v0.3.0 | Console do Firebase mostra `latest.ts` atualizando e novos itens em `history` com `ts` |
| F14 | Eventos (alarmes, gestos, botão, conexão) | Obrigatória | Firebase | v0.3.0 | Cada alarme cria um item em `events` com tipo, valor e `reconhecido` |
| F15 | Dashboard com login, tempo real e online/offline | Obrigatória | Web | v0.4.0 | Valores mudam sem recarregar; desligar a placa mostra "offline" em até 15 s |
| F16 | Gráficos de 3 grandezas com filtro de período | Obrigatória | Web | v0.4.0 | Escolher "15 min" ou "24 h" altera os gráficos de temperatura/umidade, luz e ruído |
| F17 | Comandos: LED, mensagem, limite de ruído, temperatura máxima, reconhecer | Obrigatória | Web, LED RGB, OLED | v1.0.0 | Comando enviado aparece como "executado" com resultado e latência em até 5 s |
| F18 | Alarme sinalizado no dashboard | Obrigatória | Web | v1.0.0 | Alarme ativo mostra faixa vermelha no dashboard em até 5 s |
| F22 | Perfis de uso (estudos, academia, área social) | Obrigatória | Botão, OLED, Web | v1.0.0 | Segurar o botão na tela Perfil troca o perfil e os limites; o comando "perfil" do dashboard faz o mesmo e aparece em `config.perfil` |
| F19 | Exportação CSV do histórico | Desejável | Web | v1.0.0 | Botão "Exportar CSV" baixa arquivo com as leituras do período |
| F20 | Fila de eventos sem rede e reenvio | Desejável | Firebase | v1.0.0 | Eventos gerados offline aparecem no dashboard após a reconexão |
| F21 | Dashboard publicado no Firebase Hosting e adaptado ao celular | Desejável | Web | v1.0.0 | Abrir a URL do Hosting no celular mostra o layout em uma coluna |

## 6. Interfaces

### Local

Mapa de telas (o cabeçalho mostra `W` = Wi-Fi ok, `N` = nuvem ok e a posição, ex. `3/6`):

```
Resumo -> Ambiente -> Ruido -> Alarme -> Conexao -> Perfil -> Mensagem -> (volta ao Resumo)
```

| Entrada | Função |
|---|---|
| Botão, toque curto | Próxima tela |
| Botão, segurar 0,8 s | Reconhecer alarme (na tela Perfil: troca o perfil de uso) |
| Gesto para a direita / esquerda | Próxima / tela anterior |
| Gesto para cima | Reconhecer alarme |
| Gesto para baixo | Voltar ao Resumo |
| Aproximar a mão | Acende o OLED (apaga após 1 min sem uso, exceto com alarme ativo) |
| Slider | Limite de ruído (50 a 2000); abre a tela Ruído ao mexer |

| Saída | Significado |
|---|---|
| LED RGB verde / amarelo / vermelho | Normal / atenção (alguma condição fora) / alarme (pisca até ser reconhecido) |
| LED RGB com cor escolhida | Comando do dashboard (vale 60 s) |
| Bargraph (0 a 4 LEDs) | Ruído em relação ao limite: 25%, 50%, 75%, 100% e acima |
| Azul ao ligar | Inicializando e calibrando o silêncio (3 s) |

### Remota

Esboço do dashboard:

```
+---------------------------------------------------------------+
| Monitor de Conforto da Sala     [online] visto às 10:32  Sair |
| [ALARME: ruido_alto (não reconhecido)  (Reconhecer)]          |
| Temp | Umid | Luz | Ruído | Vibração | Conforto | Estado      |
+-------------------------------+-------------------------------+
| Comandos                      | Eventos (últimos 20)          |
|  LED [cor] Mensagem [texto]   |  hora | tipo | valor | rec.   |
|  Limite ruído | Temp máx      |                               |
|  Últimos comandos + estado    |                               |
+-------------------------------+-------------------------------+
| Histórico [15min|1h|6h|24h|7d] [CSV]                          |
|  Temp/Umid      |  Luz         |  Ruído médio/pico            |
+---------------------------------------------------------------+
```

Comandos (`commands/{id}`):

| tipo | valor | Efeito na placa |
|---|---|---|
| `led` | `auto`, `vermelho`, `verde`, `azul`, `amarelo`, `ciano`, `magenta`, `branco`, `apagado` | Cor fixa por 60 s (`auto` volta ao normal) |
| `mensagem` | texto até 60 caracteres | Abre a tela Mensagem com o texto |
| `limite_ruido` | número 50–2000 | Novo limite de ruído |
| `limite_temp` | número (°C) | Nova temperatura máxima |
| `reconhecer` | `true` | Reconhece o alarme ativo |
| `perfil` | `estudos`, `academia`, `social` | Aplica os limites do perfil |

Perfis de uso (valores iniciais; o slider e os comandos ajustam depois):

| Perfil | Temperatura | Umidade máx. | Luz mín. | Limite de ruído | Justificativa |
|---|---|---|---|---|---|
| Sala de estudos | 20–25 °C | 65% | 300 lux | 300 | Concentração exige silêncio e boa iluminação para leitura |
| Academia | 18–24 °C | 70% | 200 lux | 1200 | Esforço físico pede ambiente mais fresco; música e conversa são toleradas |
| Área social | 20–27 °C | 70% | 100 lux | 800 | Conversa normal é esperada; luz ambiente mais baixa é aceitável |

## 7. Arquitetura e dados

```mermaid
flowchart TB
  U1[Usuário local] <-->|botão, gestos, slider, OLED, LEDs| P
  subgraph P[BlackBoard Wisdom - ESP32]
    C1[Núcleo 1: sensores, alarmes, interface local]
    C0[Núcleo 0: Wi-Fi, login, envio, comandos]
    C1 <-->|estado com mutex + fila de eventos| C0
  end
  C0 -->|sobe: latest, status, history, events| F[(Firebase Realtime Database)]
  F -->|desce: commands, config| C0
  F <-->|SDK web, tempo real| D[Dashboard web]
  A[Firebase Authentication] -.token.-> C0
  A -.login.-> D
  D <--> U2[Usuário remoto]
```

**Estrutura do banco:**

```
acl/{deviceId}/{uid}: "placa" | "dashboard"     (criado à mão no console)
devices/{deviceId}/
  status/    lastSeen, firmware, rssi, ip, uptime
  latest/    temp, umid, luz, prox, ruido, vibracao, conforto, nivel, alarme, reconhecido, tela, ts
  history/{pushId}/   ts, temp, umid, luz, ruidoMedio, ruidoPico, conforto
  events/{pushId}/    ts, tipo, valor, reconhecido?, reconhecidoPor?, reconhecidoEm?
  commands/{pushId}/  tipo, valor, estado, criadoEm, criadoPor, executadoEm, resultado
  config/    perfil, tempMin, tempMax, umidMax, luzMin, limRuido, origem, atualizadoEm
```

**Frequência de envio e justificativas:**

- `latest` e `status`: a cada 5 s (RF04). `lastSeen` usa o horário do servidor.
- `history`: a cada 30 s (RF05). Conforto térmico e luz mudam em minutos, então 30 s registra a tendência sem desperdício: são 2.880 registros/dia, cerca de 0,4 MB/dia, bem abaixo do 1 GB do plano Spark. Para o ruído, cada registro guarda a média e o pico dos 30 s, assim picos curtos não se perdem. Picos que viram alarme também são registrados como evento na hora.
- `commands`: a placa busca os pendentes a cada 2 s.
- `events`: enviados assim que acontecem. Sem rede, ficam numa fila de até 30 eventos.
- Horário: `ts` usa o timestamp do servidor (`{".sv":"timestamp"}`), e a placa sincroniza a hora por NTP para mostrar no OLED e descartar comandos antigos.

**Decisões do modelo:**

- **Offline:** o dashboard considera a placa offline se `status.lastSeen` tiver mais de 15 s (3 envios perdidos).
- **Perfil de uso:** aplicar um perfil substitui todos os limites pelos valores dele. Depois disso, o slider e os comandos ajustam limites individuais sem trocar o perfil.
- **Conflito de limite:** vale a última alteração. O slider só altera o limite quando é mexido, então um limite vindo do dashboard não é sobrescrito pela posição parada do slider. Ao ligar, vale o `config` do banco. Se o slider foi mexido sem rede, a alteração local é enviada ao reconectar.
- **Comando repetido:** a placa só busca comandos com `estado = pendente` e marca `executado` ou `erro` com o horário. Ela também guarda os 10 últimos IDs executados para não repetir um comando cuja confirmação falhou. Comandos com mais de 10 minutos são marcados como `erro: expirado`.
- **Eventos rápidos:** gestos, botão, picos de ruído e vibração são detectados no loop local (sem esperar os 5 s) e enviados como eventos.

**Regras de acesso** (`firebase/database.rules.json`):

- Nada é público e o modo de teste não é usado.
- Só usuários autenticados cujo UID esteja em `acl/{deviceId}` leem e escrevem em `devices/{deviceId}`.
- `commands` só aceita os 5 tipos conhecidos e os estados `pendente`, `executado` e `erro`.
- `config.limRuido` precisa ficar entre 50 e 2000, e `config.tempMax` abaixo de 45.
- Os índices em `ts`, `estado` e `criadoEm` permitem que as consultas tragam só o período e os itens necessários.

## 8. Riscos e plano B

| Risco | Plano B |
|---|---|
| Rede da faculdade com portal de login ou 5 GHz | Roteador do celular em 2,4 GHz |
| OLED não ser SSD1306 (tela com lixo) | Trocar o construtor para `U8G2_SH1106_128X64_NONAME_F_HW_I2C` |
| Gestos do APDS-9960 conflitarem com a leitura de luz | Ler a luz com menos frequência; em último caso, o botão cobre a navegação |
| Microfone com ruído de fundo alto | Calibração do silêncio no boot (já implementada) e faixa ajustável |
| Acelerômetro disparar ao apertar o botão | Aumentar `LIMIAR_VIOLACAO_G` em `config.h` |
| Falha do Firebase no dia | Interface local continua funcionando (RNF01); demonstrar o histórico com dados já gravados |
| Falta de tempo | Cortar itens desejáveis e refinamento visual, mantendo o fluxo sensor → nuvem → dashboard → comando → atuador |

## 9. Aprimoramentos futuros

- Acionar o ar-condicionado ou um ventilador pelo relé e indicar a abertura de janela com o servo.
- Notificações de alarme por Telegram.
- Configuração do Wi-Fi sem regravar o firmware (portal de configuração).
- Atualização do firmware pela rede (OTA).
- Validar o certificado TLS do Google (hoje usa `setInsecure`).
- Guardar o histórico na flash quando estiver sem rede e reenviar depois.
- Calibrar o ruído com um decibelímetro para mostrar valores aproximados em dB.
- Painel com várias salas.

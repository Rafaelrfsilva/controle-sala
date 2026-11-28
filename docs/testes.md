# Tabela de testes

Preencham a coluna **Resultado obtido** durante os testes (✅ passou / ❌ falhou + observação) e guardem evidências (foto, print ou vídeo) em `docs/img/`.

| ID | Requisito | Procedimento | Resultado esperado | Resultado obtido |
|---|---|---|---|---|
| T01 | RF01 | Ligar a placa e abrir o monitor serial | Linha `HTU21D:1 APDS9960:1 MMA8452Q:1` e leituras a cada 5 s | |
| T02 | RF01 | Soprar ar quente perto do HTU21D | Temperatura e umidade sobem na tela Ambiente | |
| T03 | RF01 | Cobrir o sensor de luz com a mão | Luz cai, item fica "X" e LED amarelo | |
| T04 | RF01 | Bater palmas perto do microfone | Nível de ruído sobe e o bargraph acende mais LEDs | |
| T05 | RF01 | Aproximar a mão com a tela apagada | OLED acende e evento `presenca` é registrado | |
| T06 | RF01, RF02 | Gesto para a direita e para a esquerda sobre o sensor | Tela avança e volta; evento `gesto` | |
| T07 | RF01, RF10 | Sacudir a placa | Alarme `violacao`, LED vermelho piscando, tela Alarme | |
| T08 | RF02 | Toque curto no botão 7 vezes | Passa pelas 7 telas e volta ao Resumo | |
| T09 | RF02 | Abrir a tela Conexão com e sem Wi-Fi | Mostra IP, RSSI, nuvem ok/offline e hora | |
| T10 | RF03 | Mover o slider e esperar 1,5 s | Limite muda na tela Ruído; `config.limRuido` atualiza com `origem: placa` | |
| T11 | RF04 | Observar `devices/wisdom-01/latest/ts` no console | Atualiza a cada ~5 s | |
| T12 | RF05 | Deixar ligado 5 min | Cerca de 10 registros novos em `history`, cada um com `ts` | |
| T13 | RF06 | Abrir o dashboard e desligar a placa da tomada | Valores param e o status vira "offline" em até 15 s | |
| T14 | RF07 | Trocar o filtro entre 15 min, 1 h e 24 h | Os 3 gráficos são redesenhados com o período escolhido | |
| T15 | RF08, RF09 | Enviar cor "azul" pelo dashboard | LED fica azul; comando aparece "executado" com latência | |
| T16 | RF08, RF09 | Enviar a mensagem "Teste 123" | OLED abre a tela Mensagem com o texto; comando "executado" | |
| T17 | RF08, RF09 | Enviar limite de ruído 300 | Tela Ruído mostra lim 300; `config.origem = dashboard` | |
| T18 | RF09 | Enviar limite de ruído 5000 | Comando aparece como "erro" (fora da faixa) ou é recusado pelas regras | |
| T19 | RF10 | Fazer barulho contínuo por mais de 5 s | Alarme `ruido_alto` no OLED, LED vermelho, faixa no dashboard e evento registrado | |
| T20 | RF10 | Reconhecer por gesto para cima, botão longo e dashboard | LED para de piscar; evento `reconhecimento`; alarme marcado como reconhecido | |
| T21 | RNF01 | Desligar o roteador por 1 min e religar | Interface local e alarmes seguem funcionando; placa reconecta sozinha e envia os eventos da fila | |
| T22 | RNF02 | Apertar o botão rapidamente com Wi-Fi conectado | Tela troca imediatamente, sem travamentos | |
| T23 | RNF03 | Acessar `https://<projeto>.firebaseio.com/devices.json` sem login | Resposta `Permission denied` | |
| T24 | RNF03 | Entrar no dashboard com um usuário fora do `acl` | Nenhum dado aparece (permissão negada) | |
| T25 | RNF04 | Procurar senha ou chave no repositório (`git grep -i password`) | Só aparecem os arquivos `.example` com valores fictícios | |
| T28 | RF03, RF08 | Na tela Perfil, segurar o botão até passar pelos 3 perfis | Nome e limites mudam no OLED; `config.perfil` muda no banco com `origem: placa` | |
| T29 | RF08, RF09 | No dashboard, aplicar o perfil "Academia" | Placa mostra Academia, limite de ruído 1200; comando "executado" | |
| T26 | Desejável | Clicar em "Exportar CSV" | Baixa o CSV com as leituras do período | |
| T27 | Desejável | Medir a latência média de 5 comandos (coluna "Latência") | Registrar a média: ____ s | |

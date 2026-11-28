# Tabela de testes

Preencher **Resultado obtido** somente após executar (passou ou falhou, com observação). Evidências em `docs/img/`.

| ID | Requisito | Procedimento | Resultado esperado | Resultado obtido |
|---|---|---|---|---|
| T01 | RF01 | Soprar ar quente perto do HTU21D | Temperatura e umidade sobem na tela Ambiente | OK |
| T02 | RF01 | Cobrir o sensor de luz com a mão | Luz cai, item fica "X" e LED amarelo | OK |
| T03 | RF01 | Bater palmas perto do microfone | Nível de ruído sobe e o bargraph acende mais LEDs | OK |
| T04 | RF01 | Aproximar a mão com a tela apagada | OLED acende e evento `presenca` é registrado | OK |
| T05 | RF01, RF02 | Gesto para a direita e para a esquerda sobre o sensor | Tela avança e volta; evento `gesto` | OK |
| T06 | RF01, RF10 | Sacudir a placa | Alarme `violacao`, LED vermelho piscando, tela Alarme | OK |
| T07 | RF02 | Toque curto no botão 7 vezes | Passa pelas 7 telas e volta ao Resumo | OK |
| T08 | RF02 | Abrir a tela Conexão com e sem Wi-Fi | Mostra IP, RSSI, nuvem ok/offline e hora | OK |
| T09 | RF03 | Mover o slider e esperar 1,5 s | Limite muda na tela Ruído; `config.limRuido` atualiza com `origem: placa` | OK |
| T10 | RF04 | Observar `devices/wisdom-01/latest/ts` no console | Atualiza a cada ~5 s | OK |
| T11 | RF05 | Deixar ligado 5 min | Cerca de 10 registros novos em `history`, cada um com `ts` | OK |
| T12 | RF06 | Abrir o dashboard e desligar a placa da tomada | Valores param e o status vira "offline" em até 15 s | OK |
| T13 | RF07 | Trocar o filtro entre 15 min, 1 h e 24 h | Os 3 gráficos são redesenhados com o período escolhido | OK |
| T14 | RF08, RF09 | Enviar cor "azul" pelo dashboard | LED fica azul; comando aparece "executado" com latência | OK |
| T15 | RF08, RF09 | Enviar a mensagem "Teste 123" | OLED abre a tela Mensagem com o texto; comando "executado" | OK |
| T16 | RF08, RF09 | Enviar limite de ruído 300 | Tela Ruído mostra lim 300; `config.origem = dashboard` | OK |
| T17 | RF10 | Fazer barulho contínuo por mais de 10 s | Alarme `ruido_alto` no OLED, LED vermelho, faixa no dashboard e evento registrado | OK |
| T18 | RNF01 | Cortar a internet por 1 min e depois restaurar | Interface local e alarmes seguem funcionando; placa reconecta sozinha e envia os eventos da fila | OK |
| T19 | RNF02 | Apertar o botão rapidamente com Wi-Fi conectado | Tela troca imediatamente, sem travamentos | OK |
| T20 | RNF03 | Acessar `devices.json` sem login e entrar no dashboard com um usuário fora do `acl` | Acesso negado nos dois casos | OK |
| T21 | RNF04 | Procurar chaves, senhas e arquivos de credenciais no histórico do Git | Só os arquivos `.example`, com valores fictícios | OK (commit b9d3ad6) |

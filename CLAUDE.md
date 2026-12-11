# P’Aims: contexto do projeto

Treino de mira estilo Aim Lab para CS2, feito para o dono do repositório (peaga7b). App nativo de Windows em C com raylib, compilado a partir do Linux. O app se atualiza sozinho a partir deste repositório.

Este arquivo existe para continuar o trabalho em outra sessão do Claude (ex.: Claude Desktop) sem perder contexto.

## Como o usuário quer trabalhar

- Respostas em português do Brasil, curtas e diretas.
- Não fazer perguntas desnecessárias: decidir e seguir.
- Toda mudança vira versão nova publicada aqui. Ele não quer baixar zip na mão.

## Estado atual (v3.8.0)

| Área | O que tem |
| --- | --- |
| Modos | Gridshot, Sixshot, Flick 180, Microgrid, Microshot, Movshot, Headshot (boneco na altura da cabeça, só horizontal), Tracking, Switch. 60 s cada. Os 3 da 3.8.0 cobrem mecânicas de cenários populares do KovaaK's que faltavam (nomes próprios, sem copiar cenário): Movshot = clique em alvo andando (tipo Pasu): 4 alvos de 1,0°, 6–16 °/s, quicam na área ±20° x −5..13°; Flick 180 = um alvo de 1,3° por vez a até ±90° de yaw, sempre ≥25° da mira; Switch = troca de alvo (tipo voxTargetSwitch): 3 alvos de 1,2° em strafe 15–30 °/s, segurar o botão em cima tira 0,55 s de vida, precisão = tempo em cima / tempo atirando, sem leitura de sens nem throughput. |
| Mira | Personalizável (cor, tamanho, espessura, espaço, opacidade, ponto, contorno, estilo T). Importa código de mira do CS2 colado da área de transferência. |
| Sensibilidade | Igual ao CS2: 0,022° por count, FOV vertical 73,74° (90 em 4:3). Raw input, FPS sem limite. |
| Janela | Abre em tela cheia sem borda (Alt+Tab funciona; perder o foco pausa). F11 ou Alt+Enter alterna pra janela 1280x720 (`ToggleBorderlessWindowed`). Até a 3.3.0 era tela cheia exclusiva e o Alt+Tab não funcionava. |
| Playlist | 4 treinos que passam sozinhos (`PLS[4]`, selecionado em `plCur`): 5 min (4 exercícios, "Super rápido"), 10 min (8, "Rápido"), 15 min (12, "Médio"), 30 min (24, "Completo", o antigo "Treino rápido"). Exercícios de 60 s; limite de tempo = exercícios × 75 s. Blocos: aquecimento, flick, microajuste, rastreio, pico, fechamento (os curtos pulam blocos). A aba abre no último treino feito. |
| Progresso | Gráfico por modo (média móvel, marcas de troca de sens, tooltip), recordes, evolução, últimas sessões. Botão "Por sens" (`SensChart`): throughput médio por sens (Tracking: % na mira), margem de 90% (média ± 1,645 EP), % vs sens atual, 8 sens mais jogadas. |
| Tracking | Facilitado na 3.4.0: alvo 2,0° (era 1,4°), velocidade 16–38 °/s (era 25–55), troca de direção a cada 0,6–1,8 s (era 0,35–1,45), oscilação vertical ±1,5° (era ±3°). Notas de Tracking antes e depois da 3.4.0 não são comparáveis. |
| Teste de sens | A x B às cegas, ~7 min: 1 min de aquecimento (Gridshot) + 8 blocos de 45 s na ordem ABBA BAAB (4 pares, um por modo: Microgrid, Sixshot, Headshot, Tracking), 8 s iniciais de cada bloco descartados, bootstrap, decisão somando 2+ dias e até 6 testes. Até a 3.3.0 eram 16 blocos (~14 min); o usuário achou longo. |
| Leitura | Cada sessão gera um sinal (sens alta / baixa / nada). 5 de 8 sessões no mesmo lado sugerem um Teste de sens. |
| Descanso | Popup (estado `S_REST`) que conta só o tempo jogando: 20 min seguidos → pausa de 1 min (olhos longe, mãos, punhos, água); 60 min → pausa longa de 6 min (levantar, alongar). 3 min fora do jogo zeram a conta curta; 10 min zeram as duas. Aparece só entre exercícios (playlist, Jogar de novo, clicar num modo, Começar treino), nunca no meio nem no Teste de sens. Pular (Esc) lembra de novo em 5 min de jogo (10 min a longa). Desliga em Mira > "Lembrete de descanso" (`C.rest`). Base: Cleveland Clinic (6–10 min por hora para jogadores de esports), meta-análise de micro-pausas (PLOS ONE 2022: menos fadiga, efeito pequeno no desempenho), regra 20-20-20 da AOA (evidência fraca), prática distribuída em aprendizado motor (Lee e Genovese 1988). |
| Tela de load | `Splash()` antes do loop principal: logo, mira do usuário (`DrawX` com zoom 3) com anéis girando, barra de progresso entre as etapas (fonte → áudio → gráficos) e status da checagem de atualização. Fica no mínimo 1,4 s e espera a checagem até 3,5 s; qualquer tecla ou clique pula. |
| Atualização | Ao abrir, confere `version.txt` neste repo; se for maior, baixa `dist/PAims.exe`, troca o executável e reinicia. |

Abas do menu (índice de `page`): 0 Treinar, 1 Playlist, 2 Teste de sens, 3 Progresso, 4 Sensibilidade, 5 Mira.

## Estrutura

```
src/main.c       todo o app (UI, jogo, análise, teste de sens, configuração)
src/updater.c/.h atualização automática (WinHTTP; stub fora do Windows)
res/paims.rc     ícone (GLFW_ICON) e informações de versão do .exe
res/paims.ico    ícone (gerado por tools/icon.py, cairo + Pillow)
build.sh         compila dist/PAims.exe (baixa raylib 5.5 mingw se faltar)
version.txt      versão publicada; o app compara com APPVER
dist/PAims.exe   executável que o app baixa ao se atualizar
```

## Publicar uma versão nova (sempre fazer assim)

1. Mudar o código em `src/`.
2. Aumentar `APPVER` em `src/main.c` (ex.: `"3.3.1"`) e pôr o mesmo número em `version.txt`. Aumentar também `FILEVERSION`/`PRODUCTVERSION` e as strings em `res/paims.rc`.
3. `./build.sh` (precisa de `gcc-mingw-w64-x86-64`; no Ubuntu: `apt-get install gcc-mingw-w64-x86-64`). No Windows do usuário: WinLibs (`winget install BrechtSanders.WinLibs.POSIX.UCRT`) e os mesmos comandos do `build.sh` sem o prefixo `x86_64-w64-mingw32-` (`windres`, `gcc`, `strip`); o repo fica em `Documentos\paims` (OneDrive).
4. Commit de `src/`, `res/`, `version.txt` e `dist/PAims.exe`; push em `main`.
5. Conferir: `curl https://raw.githubusercontent.com/peaga7b/paims/main/version.txt`.

O app só aceita o download se tiver mais de 100 KB e começar com `MZ`. Nunca subir `version.txt` sem subir o `.exe` junto.

## Testar sem Windows (no Windows: mesmo `MIRA_SHOT=1` rodando o .exe; as screenshots saem na pasta de trabalho)

Compilar para Linux com raylib 5.5 linux_amd64 e rodar com `MIRA_SHOT=1` em `xvfb-run` (com `LIBGL_ALWAYS_SOFTWARE=1`). Nesse modo o app usa dados falsos (`FakeData`), não lê nem grava o cfg real, passa pelas telas e salva screenshots (`w_*.png`, `x_*.png`) pelos ganchos no fim do loop principal (`if(test){...}`).

```
gcc -O2 src/main.c src/updater.c -Iraylib/include raylib/lib/libraylib.a \
  /usr/lib/x86_64-linux-gnu/libGL.so.1 /usr/lib/x86_64-linux-gnu/libX11.so.6 -lm -lpthread -ldl -lrt -o paims_lin
MIRA_SHOT=1 LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -s "-screen 0 1600x900x24" ./paims_lin
```

Cuidado com strings em C: `"P\xE2\x80\x99Aims"` quebra (o `A` vira parte do escape hex). Usar `"P\xE2\x80\x99" "Aims"`.

## Dados do usuário

Arquivo `paims.cfg` ao lado do .exe (texto, uma linha por registro). Na primeira execução renomeia `miralab.cfg` antigo, se existir.

| Linha | Campos |
| --- | --- |
| `cfg3` | sens dpi r g b a tamanho espessura espaço alturaRef contorno ponto T mostrarFPS descanso (o último falta nos arquivos antigos = 1) |
| `best` | recorde por modo (6 valores, ids abaixo) |
| `s` | sessão: data id modo sens pontos precisão f conf ttk kills throughput sinal |
| `tr` | teste de sens: data A B diferença lo hi n + 8 pares (razão, modo) |
| `ch` | troca decidida: data de para diferença trocou(1/0) |
| `pl` | treino da playlist: data feitos minutos total (total = nº de exercícios do treino; falta nas linhas antigas = 24) |
| `lock` | trava de adaptação até (data) e último teste decidido |
| `adv` | legado da v2, ignorado (A.phase forçado a 0) |

IDs de modo (salvos no arquivo, não mudar): 0 Gridshot, 1 Sixshot, 2 Microshot, 3 Tracking, 4 Microgrid, 5 Headshot, 6 Movshot, 7 Flick 180, 8 Switch. Ordem de exibição: `ORD = {0,1,7,4,2,6,5,3,8}`. A linha `best` tem um valor por modo (lida em laço; arquivos antigos têm 6). Playlists de 15 e 30 min usam os modos novos; o Teste de sens continua só com Microgrid, Sixshot, Headshot e Tracking.

## Como a sens é analisada

- **Primeiro movimento do flick:** caminho reamostrado a 2 ms, velocidade numa janela de 6 amostras; o fim do movimento principal é quando a velocidade cai abaixo de 25% do pico. Erro = (onde parou − distância) / distância.
- **Sinal da sessão:** ≥45% dos flicks passando do alvo = sens alta; ≥80% curtos e ≤10% passando = sens baixa. Ficar um pouco curto é normal (modelo de minimização) e não conta. Tracking: adiantado >25 ms e velocidade >105% = alta; atrasado >80 ms e <90% = baixa.
- **Throughput:** padrão ISO 9241-411. Largura efetiva = 4,133 × desvio do clique no eixo do flick; ID = log2(A/We + 1); TP = ID / tempo médio. Primeiros 10 s da sessão (8 s no teste) não contam.
- **Teste de sens:** cada par de blocos vizinhos (um A, um B) usa o mesmo modo; razão B/A − 1 por par. Teste vale com 3+ pares. Margem mostrada = bootstrap 90%. Decisão de trocar (somando até 6 testes do mesmo par A/B, 2+ dias diferentes): média ≥ +3% e limite de 97,5% acima de 0. Ficar com A: simétrico. Empate com 3+ dias ou margem dentro de ±3% = fica com A. Depois de trocar: 14 dias de trava.
- **Simulação da regra** (400 rodadas, ruído de 6% por bloco, feita com 16 blocos por teste): troca à toa em ~6% quando não há diferença; detecta +6% em ~95%. Com 8 blocos cada dia rende metade dos pares: 2 dias detectam menos; 3–4 dias chegam perto do número antigo. Não foi simulado de novo.

Plano e pesquisa completos (com fontes): https://claude.ai/artifact/9hYHKM5Pf1MAht36Godo82

## Código de mira do CS2

Base 57 com o alfabeto `ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789`, lido de trás pra frente; byte 0 = soma dos outros (mod 256).

- `CS` + 44 caracteres (CS2 atual, 32 bytes, versão 1): altura de tela nos bytes 2–3, estilo/ponto/T no byte 4, RGBA 5–8, espessura e contorno no 13, espaço (int16) 14–15, tamanho 16. Medidas em pixels na altura de tela do código; o app escala pra tela real. Conferido com o exemplo da biblioteca csgo-sharecode (tamanho 5, espessura 1, espaço 0, 768p).
- `CSGO-xxxxx-…` (antigo, 18 bytes): versões 3/4 em pixels; versão 1 em unidades do CS:GO, convertidas por aproximação (480p de referência). Não conferido com código real.

## Pendências e ideias

- Confirmar no Windows: tela cheia sem borda + F11, raw input, ícone, atualização automática 3.3.0 → 3.4.0.
- `src/main.c` está grande e denso; separar em arquivos se for crescer muito.
- A versão web antiga (artifact "MiraLab", tema laranja) está abandonada; não atualizar.

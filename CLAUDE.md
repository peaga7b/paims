# P’Aims: contexto do projeto

Treino de mira estilo Aim Lab para CS2, feito para o dono do repositório (peaga7b). App nativo de Windows em C com raylib, compilado a partir do Linux. O app se atualiza sozinho a partir deste repositório.

Este arquivo existe para continuar o trabalho em outra sessão do Claude (ex.: Claude Desktop) sem perder contexto.

## Como o usuário quer trabalhar

- Respostas em português do Brasil, curtas e diretas.
- Não fazer perguntas desnecessárias: decidir e seguir.
- Toda mudança vira versão nova publicada aqui. Ele não quer baixar zip na mão.

## Estado atual (v3.3.0)

| Área | O que tem |
| --- | --- |
| Modos | Gridshot, Sixshot, Microgrid, Microshot, Headshot (boneco na altura da cabeça, só horizontal), Tracking. 60 s cada. |
| Mira | Personalizável (cor, tamanho, espessura, espaço, opacidade, ponto, contorno, estilo T). Importa código de mira do CS2 colado da área de transferência. |
| Sensibilidade | Igual ao CS2: 0,022° por count, FOV vertical 73,74° (90 em 4:3). Raw input, FPS sem limite, tela cheia exclusiva. |
| Playlist | "Treino rápido": 24 exercícios de 60 s (~30 min), passa sozinho. Blocos: aquecimento, flick, microajuste, rastreio, pico, fechamento. |
| Progresso | Gráfico por modo (média móvel, marcas de troca de sens, tooltip), recordes, evolução, últimas sessões. |
| Teste de sens | A x B às cegas, 2 min de aquecimento + 16 blocos de 45 s na ordem ABBA BAAB ×2, 8 s iniciais de cada bloco descartados, bootstrap, decisão somando 2+ dias. |
| Leitura | Cada sessão gera um sinal (sens alta / baixa / nada). 5 de 8 sessões no mesmo lado sugerem um Teste de sens. |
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
3. `./build.sh` (precisa de `gcc-mingw-w64-x86-64`; no Ubuntu: `apt-get install gcc-mingw-w64-x86-64`).
4. Commit de `src/`, `res/`, `version.txt` e `dist/PAims.exe`; push em `main`.
5. Conferir: `curl https://raw.githubusercontent.com/peaga7b/paims/main/version.txt`.

O app só aceita o download se tiver mais de 100 KB e começar com `MZ`. Nunca subir `version.txt` sem subir o `.exe` junto.

## Testar sem Windows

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
| `cfg3` | sens dpi r g b a tamanho espessura espaço alturaRef contorno ponto T mostrarFPS |
| `best` | recorde por modo (6 valores, ids abaixo) |
| `s` | sessão: data id modo sens pontos precisão f conf ttk kills throughput sinal |
| `tr` | teste de sens: data A B diferença lo hi n + 8 pares (razão, modo) |
| `ch` | troca decidida: data de para diferença trocou(1/0) |
| `pl` | treino rápido: data feitos minutos |
| `lock` | trava de adaptação até (data) e último teste decidido |
| `adv` | legado da v2, ignorado (A.phase forçado a 0) |

IDs de modo (salvos no arquivo, não mudar): 0 Gridshot, 1 Sixshot, 2 Microshot, 3 Tracking, 4 Microgrid, 5 Headshot. Ordem de exibição: `ORD = {0,1,4,2,5,3}`.

## Como a sens é analisada

- **Primeiro movimento do flick:** caminho reamostrado a 2 ms, velocidade numa janela de 6 amostras; o fim do movimento principal é quando a velocidade cai abaixo de 25% do pico. Erro = (onde parou − distância) / distância.
- **Sinal da sessão:** ≥45% dos flicks passando do alvo = sens alta; ≥80% curtos e ≤10% passando = sens baixa. Ficar um pouco curto é normal (modelo de minimização) e não conta. Tracking: adiantado >25 ms e velocidade >105% = alta; atrasado >80 ms e <90% = baixa.
- **Throughput:** padrão ISO 9241-411. Largura efetiva = 4,133 × desvio do clique no eixo do flick; ID = log2(A/We + 1); TP = ID / tempo médio. Primeiros 10 s da sessão (8 s no teste) não contam.
- **Teste de sens:** cada par de blocos vizinhos (um A, um B) usa o mesmo modo; razão B/A − 1 por par. Margem mostrada = bootstrap 90%. Decisão de trocar (somando até 4 testes do mesmo par A/B, 2+ dias diferentes): média ≥ +3% e limite de 97,5% acima de 0. Ficar com A: simétrico. Empate com 3+ dias ou margem dentro de ±3% = fica com A. Depois de trocar: 14 dias de trava.
- **Simulação da regra** (400 rodadas, ruído de 6% por bloco): troca à toa em ~6% quando não há diferença; detecta +6% em ~95%.

Plano e pesquisa completos (com fontes): https://claude.ai/artifact/9hYHKM5Pf1MAht36Godo82

## Código de mira do CS2

Base 57 com o alfabeto `ABCDEFGHJKLMNOPQRSTUVWXYZabcdefhijkmnopqrstuvwxyz23456789`, lido de trás pra frente; byte 0 = soma dos outros (mod 256).

- `CS` + 44 caracteres (CS2 atual, 32 bytes, versão 1): altura de tela nos bytes 2–3, estilo/ponto/T no byte 4, RGBA 5–8, espessura e contorno no 13, espaço (int16) 14–15, tamanho 16. Medidas em pixels na altura de tela do código; o app escala pra tela real. Conferido com o exemplo da biblioteca csgo-sharecode (tamanho 5, espessura 1, espaço 0, 768p).
- `CSGO-xxxxx-…` (antigo, 18 bytes): versões 3/4 em pixels; versão 1 em unidades do CS:GO, convertidas por aproximação (480p de referência). Não conferido com código real.

## Pendências e ideias

- Confirmar no Windows: tela cheia, raw input, ícone, atualização automática (ainda não houve versão nova depois da 3.3.0).
- Etapa 5 do plano: gráfico de throughput por sens no Progresso.
- `src/main.c` está grande e denso; separar em arquivos se for crescer muito.
- A versão web antiga (artifact "MiraLab", tema laranja) está abandonada; não atualizar.

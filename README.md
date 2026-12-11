# P’Aims

Treino de mira estilo Aim Lab para CS2, nativo para Windows (C + raylib).

- Modos: Gridshot, Sixshot, Flick 180, Microgrid, Microshot, Movshot, Headshot, Tracking e Switch
- Sensibilidade igual à do CS2 (0,022°/count), raw input e FPS sem limite
- Playlist com treinos de 5, 10, 15 e 30 min, progresso e recordes
- Teste de sens: A x B às cegas, ~7 min em blocos intercalados (A B B A), com decisão somando 2 dias
- Tela cheia sem borda (Alt+Tab funciona); F11 ou Alt+Enter alterna pra janela
- Importa o código de mira do CS2
- Lembrete de descanso: 1 min a cada 20 min de jogo, 6 min a cada hora

## Baixar

[dist/PAims.exe](dist/PAims.exe). O app confere `version.txt` ao abrir e se atualiza sozinho.

## Publicar uma versão

1. Aumente `APPVER` em `src/main.c` e o número em `version.txt` (devem ser iguais).
2. Rode `./build.sh`.
3. Faça commit de `src/`, `version.txt` e `dist/PAims.exe` e envie para `main`.

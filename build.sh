#!/bin/sh
# Compila o PAims.exe (Windows) a partir do Linux. Requer gcc-mingw-w64-x86-64.
set -e
cd "$(dirname "$0")"
RL=raylib-5.5_win64_mingw-w64
[ -d "build/$RL" ] || { mkdir -p build; curl -sSL -o build/rl.zip "https://github.com/raysan5/raylib/releases/download/5.5/$RL.zip"; unzip -oq build/rl.zip -d build; }
x86_64-w64-mingw32-windres res/paims.rc -O coff -o build/paims.res.o
x86_64-w64-mingw32-gcc -O2 src/main.c src/updater.c build/paims.res.o -Ibuild/$RL/include build/$RL/lib/libraylib.a \
  -lopengl32 -lgdi32 -lwinmm -lwinhttp -static -mwindows -o dist/PAims.exe
x86_64-w64-mingw32-strip dist/PAims.exe
echo "ok: dist/PAims.exe"

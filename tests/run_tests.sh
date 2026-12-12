#!/bin/sh
# Teste headless da campanha inteira (Linux/WSL/MSYS2, precisa apenas de gcc).
# Usa uma SDL FALSA (tests/fakesdl) com as mesmas assinaturas da SDL2 real:
# nada aparece na tela, mas toda a logica do jogo roda e e verificada.
set -e
cd "$(dirname "$0")/.."
mkdir -p tests/out/obj tests/out/run tests/out/frames
cp -r assets config tests/out/run/
rm -rf tests/out/run/saves
for f in src/*.c; do
  [ "$f" = src/main.c ] && continue
  gcc -std=c11 -g -Wall -Wextra -Wpedantic -Werror -Iinclude -Itests/fakesdl -c "$f" -o "tests/out/obj/$(basename "$f" .c).o"
done
gcc -D_GNU_SOURCE -g -Itests/fakesdl -c tests/fakesdl/fake.c -o tests/out/fake.o
gcc -std=c11 -g -Iinclude -Itests/fakesdl -c tests/test_play.c -o tests/out/test.o
gcc tests/out/obj/*.o tests/out/fake.o tests/out/test.o -o tests/out/test_play -lm
cd tests/out && ./test_play "$(pwd)/run/"
# Opcional: python3 ../render_trace.py frames  (gera PNGs das telas; requer Pillow)

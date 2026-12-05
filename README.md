# Lendas de Eldoria

RPG 2D top-down em pixel art, escrito em C com SDL2.

## Requisitos (Windows 10)

1. Instale o [MSYS2](https://www.msys2.org/) em `C:\msys64`.
2. No terminal **MSYS2 UCRT64**, rode:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb \
       mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
       mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_image \
       mingw-w64-ucrt-x86_64-SDL2_ttf mingw-w64-ucrt-x86_64-SDL2_mixer
   ```

3. Adicione `C:\msys64\ucrt64\bin` ao PATH do Windows (para o VS Code achar o
   compilador e para o .exe achar as DLLs do SDL2).

## Compilar e rodar

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/LendasDeEldoria.exe
```

No VS Code: abra a pasta, escolha o kit **GCC (ucrt64)** quando o CMake Tools
pedir, e use F7 (compilar) / F5 (depurar).

## Controles

| Acao        | Teclas            |
|-------------|-------------------|
| Mover       | WASD / setas      |
| Correr      | Shift             |
| Pausar      | Esc / P           |
| Depuracao   | F3                |
| Tela cheia  | F11               |

## Estrutura

```
include/   cabecalhos dos modulos
src/       implementacao
assets/    sprites, mapas, musicas, sons, fontes, UI
config/    settings.ini
saves/     jogos salvos
```

## Roteiro por etapas

- [x] Etapa 1 — Nucleo: janela, loop de passo fixo, input por acoes, configuracoes
- [ ] Etapa 2 — Texturas, Player e animacao por sprite sheet
- [ ] Etapa 3 — Mapa de tiles, colisao e camera
- [ ] Etapa 4 — Texto/UI, cenas e menus
- [ ] Etapa 5 — NPCs e dialogos
- [ ] Etapa 6 — Inimigos, IA e combate
- [ ] Etapa 7 — Inventario e equipamentos
- [ ] Etapa 8 — Missoes, economia e lojas
- [ ] Etapa 9 — Audio (musica e efeitos)
- [ ] Etapa 10 — Salvar/carregar e polimento

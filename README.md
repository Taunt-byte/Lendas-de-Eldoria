# Lendas de Eldoria

RPG 2D de aventura, visão de cima, em pixel art, escrito em **C11 + SDL2**
(SDL_image, SDL_ttf, SDL_mixer) com CMake.

Explore a Vila de Aurora, a Floresta Sombria, a Caverna Cristalina e o Castelo
Sombrio. Ajude os moradores, compre equipamentos, suba de nível e derrote o Rei
Sombrio.

## Requisitos (Windows 10)

1. Instale o [MSYS2](https://www.msys2.org/) em `C:\msys64`.
2. No terminal **MSYS2 UCRT64**:

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gdb \
       mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja \
       mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-SDL2_image \
       mingw-w64-ucrt-x86_64-SDL2_ttf mingw-w64-ucrt-x86_64-SDL2_mixer
   ```

3. Adicione `C:\msys64\ucrt64\bin` ao PATH do Windows (o VS Code acha o
   compilador e o `.exe` acha as DLLs da SDL2).

## Compilar e rodar

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/LendasDeEldoria.exe
```

O CMake copia `assets/` e `config/` para junto do executável a cada build.

**VS Code:** renomeie a pasta `vscode-config` para `.vscode`, abra o projeto,
escolha o kit **GCC (ucrt64)** quando o CMake Tools pedir e use F7 (compilar)
e F5 (depurar).

## Controles

| Ação                  | Teclas                     |
|-----------------------|----------------------------|
| Mover                 | WASD / setas               |
| Correr                | Shift                      |
| Atacar (espada)       | J / Espaço                 |
| Magia (bola de fogo)  | K (gasta 6 de mana)        |
| Poção rápida          | Q                          |
| Falar / abrir baú     | E                          |
| Inventário            | I / Tab                    |
| Menu / pausa          | Esc / P                    |
| Confirmar             | Enter / E                  |
| Tela cheia            | F11                        |
| FPS e coordenadas     | F3                         |

## O jogo

- **4 regiões** conectadas, com transição em fade: vila, floresta (rio, ponte,
  clareiras), caverna escura com iluminação ao redor do herói e castelo.
- **6 inimigos** com IA própria: gosma, lobo, morcego (voo em zigue-zague),
  esqueleto (arremessa ossos), goblin e o chefe **Rei Sombrio** (investidas,
  leques de orbes e segunda fase com fúria).
- **Combate**: golpe com área, crítico, empurrão, invulnerabilidade
  temporária, números flutuantes, tremor de câmera e bola de fogo.
- **Progressão**: nível, XP, vida, mana, ataque e defesa.
- **20 itens**: consumíveis, armas, armaduras, escudos, acessórios, materiais
  e item-chave.
- **Inventário** com 24 espaços, pilhas, ordenação e **equipamento** em 4
  espaços com comparação de atributos.
- **9 NPCs** com diálogos (efeito máquina de escrever), marcadores `!`/`?`,
  duas lojas (compra e venda) e uma curandeira.
- **5 missões** (derrotar e coletar), com pré-requisitos e uma cadeia
  principal que libera a barreira do castelo.
- **3 espaços de save**, opções (volume, tela cheia, VSync, FPS), game over
  e créditos de vitória.
- **Música chiptune** para cada região, tema do chefe e 19 efeitos sonoros.

## Arquitetura

```
include/  src/        um par .h/.c por módulo
assets/               sprites, mapas, músicas, sons, fontes, interface
config/settings.ini   padrões (as escolhas do jogador vão para saves/settings.ini)
saves/                slot1.sav .. slot3.sav (texto legível)
tools/                geradores de pixel art, mapas e áudio (Python)
tests/                teste automatizado da campanha inteira
```

| Camada      | Módulos | Responsabilidade |
|-------------|---------|------------------|
| Plataforma  | `paths`, `settings`, `input`, `render`, `text`, `audio` | Arquivos, configurações, teclado por **ações**, texturas e primitivas, fontes nítidas em qualquer escala, som |
| Motor       | `camera`, `animation`, `map` | Câmera suave com tremor, sprite sheets, mapas com colisão e culling |
| Dados       | `items`, `quest`, `shop`, defs em `npc`/`enemies` | Tabelas constantes do conteúdo do jogo |
| Entidades   | `player`, `enemies`, `npc` | Movimento, estados, IA, desenho |
| Sistemas    | `combat`, `inventory`, `equipment`, `dialog` | Regras do jogo |
| Mundo       | `world` | Agrega a partida e coordena os sistemas |
| Interface   | `hud`, `inventory_ui`, `shop` (tela), `menu` | Telas e sobreposições |
| Aplicação   | `game`, `main`, `save` | Cenas, loop de passo fixo de 60 Hz, salvar e carregar |

Regras de dependência: módulos de baixo nunca incluem os de cima. `map.h` guarda
as entidades como chaves de texto (`"slime"`) e o `world` resolve essas chaves.
Assim o mapa não depende de NPCs nem de inimigos.

## Criando conteúdo

- **Itens:** adicione no `enum ItemId` (`items.h`) e na tabela de `items.c`.
- **Inimigos:** `enum EnemyType` e tabela em `enemies.c` (uma linha por criatura).
- **Missões:** `enum QuestId` e tabela em `quest.c`.
- **Mapas:** edite `tools/gerar_mapas.py` e rode `python tools/gerar_mapas.py`,
  ou edite os `.map` direto. Cada tile é um caractere, e as entidades seguem o formato:

  ```
  warp X Y L A MAPA TX TY DIRECAO [MISSAO_NECESSARIA]
  npc CHAVE X Y
  enemy CHAVE X Y
  chest X Y ITEM QTD FLAG
  sign X Y texto livre
  ```

- **Arte e som:** `python tools/gerar_sprites.py` e `python tools/gerar_audio.py`
  (requerem `pip install pillow numpy`). Você pode trocar qualquer PNG/WAV por
  arte própria, desde que mantenha o tamanho dos quadros.

## Testes

`sh tests/run_tests.sh` (Linux, WSL ou MSYS2) compila o jogo com uma SDL falsa
e **joga a campanha inteira**. O teste aceita e entrega todas as missões,
compra, vende, luta, abre baús, usa todos os warps, derrota o chefe,
salva e carrega, morre e renasce, e mexe nas opções. São 78 verificações.

## Créditos

Código, pixel art, mapas e música gerados para este projeto.
Fontes DejaVu, sob licença livre (`assets/fonts/DejaVu-LICENSE.txt`).

#!/usr/bin/env python3
"""
Lendas de Eldoria - gerador de pixel art.

Gera todos os PNGs em assets/sprites e assets/ui de forma procedural.
Requer: pip install pillow numpy
Uso:    python tools/gerar_sprites.py
"""
import math
import os
import random

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SPRITES = os.path.join(ROOT, "assets", "sprites")
UI = os.path.join(ROOT, "assets", "ui")

T = 16  # tamanho do tile


# ------------------------------------------------------------------
# Utilidades de desenho
# ------------------------------------------------------------------
def new(w, h, color=(0, 0, 0, 0)):
    return Image.new("RGBA", (w, h), color)


def px(img, x, y, c):
    if 0 <= x < img.width and 0 <= y < img.height:
        if len(c) == 3:
            c = (*c, 255)
        img.putpixel((int(x), int(y)), c)


def rect(img, x, y, w, h, c):
    x, y, w, h = int(round(x)), int(round(y)), int(round(w)), int(round(h))
    for yy in range(y, y + h):
        for xx in range(x, x + w):
            px(img, xx, yy, c)


def ellipse(img, cx, cy, rx, ry, c):
    for yy in range(int(cy - ry - 1), int(cy + ry + 2)):
        for xx in range(int(cx - rx - 1), int(cx + rx + 2)):
            dx = (xx + 0.5 - cx) / max(rx, 0.1)
            dy = (yy + 0.5 - cy) / max(ry, 0.1)
            if dx * dx + dy * dy <= 1.0:
                px(img, xx, yy, c)


def outline(img, color=(20, 16, 24, 255)):
    """Contorno escuro de 1px em volta de todos os pixels opacos."""
    src = img.copy()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            if src.getpixel((x, y))[3] != 0:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and src.getpixel((nx, ny))[3] > 128:
                    img.putpixel((x, y), color)
                    break


def shade(c, f):
    return tuple(max(0, min(255, int(v * f))) for v in c[:3]) + ((c[3],) if len(c) == 4 else (255,))


def noise_fill(img, ox, oy, w, h, base, rng, amount=0.08, specks=None, density=0.12):
    for y in range(h):
        for x in range(w):
            f = 1.0 + rng.uniform(-amount, amount)
            px(img, ox + x, oy + y, shade(base, f))
    if specks:
        for _ in range(int(w * h * density)):
            px(img, ox + rng.randrange(w), oy + rng.randrange(h), rng.choice(specks))


def paste_tile(sheet, tile, index, cols=16):
    sheet.alpha_composite(tile, ((index % cols) * T, (index // cols) * T))


# ------------------------------------------------------------------
# Tileset 16x16 (16 colunas x 3 linhas)
# ------------------------------------------------------------------
def build_tileset():
    rng = random.Random(42)
    sheet = new(16 * T, 3 * T)
    tiles = {}

    GRASS = (86, 152, 76)
    DARK_GRASS = (52, 104, 62)

    def grass(base, flowers=False, blades=False):
        t = new(T, T)
        noise_fill(t, 0, 0, T, T, base, rng, 0.05,
                   [shade(base, 0.82), shade(base, 1.15)], 0.18)
        if blades:
            for _ in range(5):
                x, y = rng.randrange(1, 15), rng.randrange(2, 15)
                px(t, x, y, shade(base, 0.7))
                px(t, x, y - 1, shade(base, 0.85))
        if flowers:
            for _ in range(4):
                x, y = rng.randrange(1, 15), rng.randrange(1, 15)
                col = rng.choice([(240, 220, 90), (235, 110, 120), (240, 240, 250), (160, 140, 240)])
                px(t, x, y, col)
                px(t, x + 1, y, shade(col, 0.8))
        return t

    tiles[0] = grass(GRASS)
    tiles[1] = grass(GRASS, blades=True)
    tiles[2] = grass(GRASS, flowers=True)

    t = new(T, T)
    noise_fill(t, 0, 0, T, T, (156, 118, 78), rng, 0.06,
               [(128, 94, 62), (178, 140, 96)], 0.2)
    tiles[3] = t

    for i, phase in ((4, 0), (5, 4)):
        t = new(T, T)
        noise_fill(t, 0, 0, T, T, (58, 112, 196), rng, 0.03)
        for row in (3, 9, 14):
            for x in range(T):
                if (x + phase + row) % 8 < 3:
                    px(t, x, row, (120, 170, 232))
        tiles[i] = t

    t = new(T, T)
    noise_fill(t, 0, 0, T, T, (226, 204, 146), rng, 0.04, [(200, 178, 120)], 0.1)
    tiles[6] = t

    t = new(T, T)  # ponte
    for x in range(T):
        for y in range(T):
            plank = (y // 4) % 2
            base = (150, 104, 60) if plank else (136, 92, 52)
            px(t, x, y, shade(base, 1 + rng.uniform(-0.05, 0.05)))
    for y in (0, 4, 8, 12):
        rect(t, 0, y, T, 1, (92, 60, 34))
    rect(t, 0, 0, 1, T, (92, 60, 34))
    rect(t, 15, 0, 1, T, (92, 60, 34))
    tiles[7] = t

    def stone_floor(base, line):
        t = new(T, T)
        noise_fill(t, 0, 0, T, T, base, rng, 0.05)
        rect(t, 0, 0, T, 1, line)
        rect(t, 0, 8, T, 1, line)
        rect(t, 0, 0, 1, 8, line)
        rect(t, 8, 8, 1, 8, line)
        return t

    tiles[8] = stone_floor((168, 164, 156), (130, 126, 120))

    t = new(T, T)
    noise_fill(t, 0, 0, T, T, (84, 74, 70), rng, 0.07, [(66, 58, 56), (104, 94, 88)], 0.2)
    tiles[9] = t

    t = new(T, T)
    base = (70, 70, 92)
    for y in range(T):
        for x in range(T):
            checker = ((x // 8) + (y // 8)) % 2
            px(t, x, y, shade(base, (1.0 if checker else 0.86) + rng.uniform(-0.03, 0.03)))
    tiles[10] = t

    t = new(T, T)
    for y in range(T):
        for x in range(T):
            base = (168, 120, 72) if (x // 4) % 2 else (156, 110, 66)
            px(t, x, y, shade(base, 1 + rng.uniform(-0.05, 0.05)))
    for x in (0, 4, 8, 12):
        rect(t, x, 0, 1, T, (110, 74, 42))
    tiles[11] = t

    t = new(T, T)
    noise_fill(t, 0, 0, T, T, (150, 34, 44), rng, 0.04)
    rect(t, 0, 0, 2, T, (210, 170, 60))
    rect(t, 14, 0, 2, T, (210, 170, 60))
    for y in range(2, T, 6):
        px(t, 7, y, (210, 170, 60))
        px(t, 8, y + 1, (210, 170, 60))
    tiles[12] = t

    tiles[13] = grass(DARK_GRASS, blades=True)

    t = new(T, T)
    for y in range(T):
        for x in range(T):
            v = math.sin((x + y * 0.6) * 0.8) + rng.uniform(-0.4, 0.4)
            px(t, x, y, (230, 90, 30) if v > 0.4 else ((250, 170, 50) if v > 0.9 else (190, 50, 20)))
    tiles[14] = t

    tiles[15] = new(T, T, (10, 8, 14, 255))

    # ---------------- objetos (fundo transparente quando faz sentido) ----
    t = new(T, T)  # arvore
    ellipse(t, 8, 6, 7, 6, (46, 116, 56))
    ellipse(t, 7, 5, 5, 4, (66, 144, 66))
    ellipse(t, 6, 4, 2, 2, (96, 176, 86))
    rect(t, 7, 11, 3, 4, (110, 74, 44))
    px(t, 7, 14, (80, 52, 30))
    outline(t)
    tiles[16] = t

    t = new(T, T)  # pinheiro
    for row in range(13):
        half = 1 + row // 2
        rect(t, 8 - half, 1 + row, half * 2, 1, (34, 86, 58) if row % 4 < 2 else (44, 104, 66))
    rect(t, 7, 14, 2, 2, (96, 64, 40))
    outline(t)
    tiles[17] = t

    t = new(T, T)  # arbusto
    ellipse(t, 8, 10, 7, 5, (60, 132, 62))
    ellipse(t, 6, 9, 3, 2, (88, 164, 80))
    px(t, 10, 9, (210, 60, 70))
    px(t, 5, 11, (210, 60, 70))
    outline(t)
    tiles[18] = t

    t = new(T, T)  # pedra
    ellipse(t, 8, 10, 6, 5, (128, 126, 132))
    ellipse(t, 7, 9, 4, 3, (158, 156, 162))
    px(t, 6, 8, (190, 190, 196))
    outline(t)
    tiles[19] = t

    t = new(T, T)  # parede de caverna
    noise_fill(t, 0, 0, T, T, (96, 82, 74), rng, 0.08, [(70, 60, 54)], 0.15)
    for _ in range(3):
        x, y = rng.randrange(2, 13), rng.randrange(2, 13)
        for k in range(4):
            px(t, x + k, y + (k % 2), (58, 48, 44))
    rect(t, 0, 13, T, 3, (62, 52, 48))
    tiles[20] = t

    def bricks(base, mortar):
        t = new(T, T)
        noise_fill(t, 0, 0, T, T, base, rng, 0.06)
        for y in (0, 4, 8, 12):
            rect(t, 0, y, T, 1, mortar)
            off = 0 if (y // 4) % 2 == 0 else 4
            for x in range(off, T, 8):
                rect(t, x, y, 1, 4, mortar)
        return t

    tiles[21] = bricks((112, 112, 128), (70, 70, 84))

    t = new(T, T)  # parede de casa
    noise_fill(t, 0, 0, T, T, (226, 208, 170), rng, 0.03)
    rect(t, 0, 0, 2, T, (122, 82, 48))
    rect(t, 14, 0, 2, T, (122, 82, 48))
    rect(t, 0, 0, T, 2, (122, 82, 48))
    tiles[22] = t

    t = new(T, T)  # telhado
    for y in range(T):
        for x in range(T):
            row = y // 4
            off = 2 if row % 2 else 0
            edge = ((x + off) % 4 == 0) or (y % 4 == 3)
            px(t, x, y, (130, 52, 40) if edge else shade((176, 72, 52), 1 + rng.uniform(-0.05, 0.05)))
    tiles[23] = t

    t = tiles[22].copy()  # porta
    rect(t, 4, 3, 8, 13, (112, 70, 38))
    rect(t, 5, 4, 6, 12, (140, 92, 52))
    rect(t, 7, 4, 1, 12, (112, 70, 38))
    px(t, 10, 10, (230, 200, 90))
    tiles[24] = t

    t = new(T, T)  # cerca
    rect(t, 0, 6, T, 2, (170, 124, 76))
    rect(t, 0, 11, T, 2, (170, 124, 76))
    for x in (2, 13):
        rect(t, x, 3, 2, 12, (146, 104, 62))
    outline(t)
    tiles[25] = t

    t = new(T, T)  # placa
    rect(t, 2, 3, 12, 7, (176, 128, 76))
    rect(t, 3, 4, 10, 5, (198, 150, 96))
    for x in (4, 7, 10):
        rect(t, x, 6, 2, 1, (110, 76, 44))
    rect(t, 7, 10, 2, 5, (130, 90, 54))
    outline(t)
    tiles[26] = t

    for i, flick in ((27, 0), (28, 1)):  # tocha na parede de castelo
        t = tiles[21].copy()
        rect(t, 7, 8, 2, 5, (100, 70, 40))
        ellipse(t, 8, 6 - flick, 2.5, 3 + flick * 0.5, (240, 140, 40))
        ellipse(t, 8, 6.5 - flick, 1.2, 1.8, (255, 230, 120))
        tiles[i] = t

    t = new(T, T)  # estalagmite
    for row in range(12):
        half = max(1, row // 2)
        rect(t, 8 - half, 3 + row, half * 2, 1, (120, 104, 96) if row % 3 else (140, 124, 112))
    outline(t)
    tiles[29] = t

    t = new(T, T)  # pilar
    rect(t, 4, 0, 8, T, (150, 150, 166))
    rect(t, 5, 0, 2, T, (186, 186, 200))
    rect(t, 3, 0, 10, 2, (120, 120, 136))
    rect(t, 3, 14, 10, 2, (120, 120, 136))
    outline(t)
    tiles[30] = t

    t = new(T, T)  # barril
    ellipse(t, 8, 9, 6, 6.5, (150, 98, 54))
    rect(t, 2, 5, 12, 1, (90, 80, 76))
    rect(t, 2, 12, 12, 1, (90, 80, 76))
    rect(t, 5, 3, 1, 12, (176, 122, 72))
    outline(t)
    tiles[31] = t

    t = tiles[22].copy()  # janela
    rect(t, 4, 4, 8, 7, (90, 62, 36))
    rect(t, 5, 5, 6, 5, (140, 196, 230))
    rect(t, 7, 5, 1, 5, (90, 62, 36))
    rect(t, 5, 7, 6, 1, (90, 62, 36))
    tiles[32] = t

    t = new(T, T)  # cogumelo
    rect(t, 7, 10, 2, 4, (230, 220, 200))
    ellipse(t, 8, 9, 4, 2.5, (200, 50, 60))
    px(t, 6, 8, (250, 250, 250))
    px(t, 9, 9, (250, 250, 250))
    outline(t)
    tiles[33] = t

    t = new(T, T)  # lapide
    rect(t, 4, 4, 8, 11, (140, 140, 150))
    ellipse(t, 8, 5, 4, 3, (140, 140, 150))
    rect(t, 7, 6, 2, 6, (100, 100, 110))
    rect(t, 5, 8, 6, 2, (100, 100, 110))
    outline(t)
    tiles[34] = t

    t = new(T, T)  # trono
    rect(t, 3, 1, 10, 14, (190, 150, 50))
    rect(t, 4, 2, 8, 7, (120, 30, 50))
    rect(t, 3, 9, 10, 3, (120, 30, 50))
    rect(t, 2, 8, 2, 7, (160, 120, 40))
    rect(t, 12, 8, 2, 7, (160, 120, 40))
    outline(t)
    tiles[35] = t

    t = new(T, T)  # bau fechado
    rect(t, 2, 5, 12, 9, (150, 96, 46))
    rect(t, 2, 5, 12, 3, (178, 120, 60))
    rect(t, 2, 8, 12, 1, (210, 170, 60))
    rect(t, 7, 8, 2, 3, (230, 200, 80))
    outline(t)
    tiles[36] = t

    t = new(T, T)  # bau aberto
    rect(t, 2, 7, 12, 7, (150, 96, 46))
    rect(t, 2, 3, 12, 3, (120, 76, 36))
    rect(t, 3, 7, 10, 2, (40, 24, 16))
    rect(t, 2, 9, 12, 1, (210, 170, 60))
    outline(t)
    tiles[37] = t

    t = new(T, T)  # poco
    ellipse(t, 8, 10, 7, 5, (150, 146, 140))
    ellipse(t, 8, 10, 4.5, 3, (40, 70, 130))
    rect(t, 2, 1, 2, 9, (120, 80, 46))
    rect(t, 12, 1, 2, 9, (120, 80, 46))
    rect(t, 1, 1, 14, 2, (170, 60, 46))
    outline(t)
    tiles[38] = t

    t = new(T, T)  # caixote
    rect(t, 2, 3, 12, 12, (176, 128, 70))
    rect(t, 2, 3, 12, 1, (130, 90, 50))
    rect(t, 2, 14, 12, 1, (130, 90, 50))
    for k in range(12):
        px(t, 2 + k, 3 + k, (130, 90, 50))
    outline(t)
    tiles[39] = t

    t = new(T, T)  # escada
    for y in range(T):
        level = y // 4
        rect(t, 0, y, T, 1, shade((120, 110, 104), 0.6 + level * 0.15))
    for y in (3, 7, 11):
        rect(t, 0, y, T, 1, (50, 44, 40))
    tiles[40] = t

    t = new(T, T)  # ossos
    rect(t, 3, 10, 7, 2, (226, 222, 206))
    rect(t, 2, 9, 2, 4, (226, 222, 206))
    rect(t, 9, 9, 2, 4, (226, 222, 206))
    ellipse(t, 12, 7, 2.5, 2.2, (226, 222, 206))
    px(t, 11, 7, (40, 30, 30))
    outline(t, (60, 50, 50, 255))
    tiles[41] = t

    t = new(T, T)  # cristais
    for cx, h in ((5, 8), (9, 11), (12, 6)):
        for row in range(h):
            half = 1 if row < 2 else 2
            rect(t, cx - half + 1, 15 - h + row, half * 2 - 1 + 1, 1, (110, 200, 240) if row % 3 else (180, 240, 255))
    outline(t, (30, 60, 100, 255))
    tiles[42] = t

    t = new(T, T)  # teia
    for k in range(T):
        px(t, k, k, (220, 220, 230, 160))
        px(t, 15 - k, k, (220, 220, 230, 120))
        px(t, 8, k, (220, 220, 230, 120))
    for r in (3, 6):
        for a in range(0, 360, 20):
            px(t, 8 + r * math.cos(math.radians(a)), 8 + r * math.sin(math.radians(a)), (220, 220, 230, 140))
    tiles[43] = t

    t = new(T, T)  # barreira magica
    for y in range(T):
        for x in range(T):
            v = math.sin((x + y) * 0.9) * 0.5 + 0.5
            px(t, x, y, (150 + int(80 * v), 80, 230, 150))
    tiles[44] = t

    t = new(T, T)  # plantacao
    noise_fill(t, 0, 0, T, T, (120, 86, 56), rng, 0.05)
    for x in (3, 8, 13):
        for y in (3, 9):
            rect(t, x - 1, y, 3, 3, (90, 160, 70))
            px(t, x, y - 1, (120, 190, 90))
    tiles[45] = t

    for idx, tile in tiles.items():
        paste_tile(sheet, tile, idx)
    sheet.save(os.path.join(SPRITES, "tileset.png"))


# ------------------------------------------------------------------
# Personagens humanoides 16x24
# ------------------------------------------------------------------
DOWN, UP, LEFT, RIGHT = 0, 1, 2, 3


def draw_humanoid(img, ox, oy, direction, step, pal, attack=False):
    """step: -1, 0, 1 (perna avancada)."""
    skin, hair, shirt, pants, boots = pal["skin"], pal["hair"], pal["shirt"], pal["pants"], pal["boots"]
    robe = pal.get("robe", False)
    bob = 1 if step != 0 else 0

    # pernas
    if not robe:
        if direction in (DOWN, UP):
            ll = 2 if step == -1 else 0
            rl = 2 if step == 1 else 0
            rect(img, ox + 5, oy + 18, 2, 4 - ll + 1, pants)
            rect(img, ox + 9, oy + 18, 2, 4 - rl + 1, pants)
            rect(img, ox + 5, oy + 22 - ll, 2, 2, boots)
            rect(img, ox + 9, oy + 22 - rl, 2, 2, boots)
        else:
            front = 1 if step != 0 else 0
            rect(img, ox + 6 - front * step, oy + 18, 2, 4, pants)
            rect(img, ox + 8 + front * step, oy + 18, 2, 4, shade(pants, 0.85))
            rect(img, ox + 6 - front * step, oy + 22, 2, 2, boots)
            rect(img, ox + 8 + front * step, oy + 22, 2, 2, shade(boots, 0.85))

    # corpo
    by = oy + 12 - bob + 1
    if robe:
        for row in range(11):
            half = 4 + row // 4
            rect(img, ox + 8 - half, by + row, half * 2, 1, shirt if row % 5 else shade(shirt, 0.9))
        rect(img, ox + 5, oy + 23, 6, 1, shade(shirt, 0.7))
    else:
        rect(img, ox + 4, by, 8, 6, shirt)
        rect(img, ox + 4, by + 5, 8, 1, pal.get("belt", shade(shirt, 0.6)))
        if "apron" in pal:
            rect(img, ox + 5, by + 1, 6, 6, pal["apron"])

    # bracos
    arm = shade(shirt, 0.85)
    if direction in (DOWN, UP):
        rect(img, ox + 3, by + 1, 1, 4, arm)
        rect(img, ox + 12, by + 1, 1, 4, arm)
        px(img, ox + 3, by + 5, skin)
        px(img, ox + 12, by + 5, skin)
        if attack:
            rect(img, ox + (12 if direction == DOWN else 3), by + 4, 1, 3, skin)
    else:
        sx = ox + 7 if direction == LEFT else ox + 8
        if attack:
            ax = ox + 1 if direction == LEFT else ox + 11
            rect(img, ax, by + 2, 4, 2, arm)
            px(img, ax if direction == LEFT else ax + 3, by + 2, skin)
        else:
            rect(img, sx, by + 1, 1, 4 + (1 if step else 0), arm)
            px(img, sx, by + 5 + (1 if step else 0), skin)

    # cabeca
    hy = oy + 2 - bob + 1
    ellipse(img, ox + 8, hy + 5, 4.5, 4.8, skin)
    if direction == DOWN:
        ellipse(img, ox + 8, hy + 2.5, 4.8, 2.8, hair)
        rect(img, ox + 3, hy + 2, 2, 4, hair)
        rect(img, ox + 11, hy + 2, 2, 4, hair)
        px(img, ox + 6, hy + 6, (30, 24, 30))
        px(img, ox + 9, hy + 6, (30, 24, 30))
        if pal.get("beard"):
            rect(img, ox + 5, hy + 8, 6, 3, pal["beard"])
    elif direction == UP:
        ellipse(img, ox + 8, hy + 4.5, 4.8, 4.8, hair)
    else:
        ellipse(img, ox + 8, hy + 3, 4.8, 3, hair)
        back = ox + 10 if direction == LEFT else ox + 3
        rect(img, back, hy + 2, 3, 5, hair)
        ex = ox + 5 if direction == LEFT else ox + 10
        px(img, ex, hy + 6, (30, 24, 30))
        if pal.get("beard"):
            rect(img, ex - (1 if direction == LEFT else 1), hy + 8, 4, 2, pal["beard"])
    if pal.get("hat"):
        hat = pal["hat"]
        rect(img, ox + 3, hy + 1, 10, 2, hat)
        rect(img, ox + 5, hy - 2, 6, 3, hat)
    if pal.get("hood"):
        hood = pal["hood"]
        ellipse(img, ox + 8, hy + 3, 5.5, 4, hood)
        if direction == DOWN:
            ellipse(img, ox + 8, hy + 6, 3.5, 3, skin)
            px(img, ox + 6, hy + 6, (30, 24, 30))
            px(img, ox + 9, hy + 6, (30, 24, 30))
        elif direction in (LEFT, RIGHT):
            fx = ox + 6 if direction == LEFT else ox + 10
            ellipse(img, fx, hy + 6, 2, 2.5, skin)
            px(img, fx - 1 if direction == LEFT else fx + 1, hy + 6, (30, 24, 30))
        else:
            ellipse(img, ox + 8, hy + 5, 5.5, 4.5, hood)


def frame_image(pal, direction, step, attack=False, sword=False):
    f = new(16, 24)
    draw_humanoid(f, 0, 0, direction, step, pal, attack)
    if sword and attack:
        if direction == RIGHT:
            rect(f, 14, 13, 2, 2, (200, 200, 210))
        elif direction == LEFT:
            rect(f, 0, 13, 2, 2, (200, 200, 210))
    outline(f)
    if pal.get("ghost"):
        for y in range(24):
            for x in range(16):
                r, g, b, a = f.getpixel((x, y))
                if a:
                    f.putpixel((x, y), (min(255, r + 40), min(255, g + 60), min(255, b + 90), 170))
    return f


HERO = dict(skin=(244, 200, 160), hair=(120, 70, 40), shirt=(52, 96, 186),
            pants=(70, 60, 54), boots=(100, 62, 36), belt=(150, 110, 50))

NPCS = [
    # 0 anciao
    dict(skin=(232, 190, 150), hair=(220, 220, 224), shirt=(110, 70, 140), pants=(0, 0, 0),
         boots=(0, 0, 0), robe=True, beard=(230, 230, 234)),
    # 1 mercadora
    dict(skin=(240, 196, 156), hair=(200, 100, 50), shirt=(60, 150, 110), pants=(90, 70, 60),
         boots=(110, 70, 40), apron=(230, 220, 190)),
    # 2 ferreiro
    dict(skin=(200, 150, 110), hair=(40, 30, 28), shirt=(140, 60, 40), pants=(60, 56, 54),
         boots=(60, 40, 30), apron=(90, 80, 70), beard=(40, 30, 28)),
    # 3 sacerdotisa
    dict(skin=(246, 210, 180), hair=(240, 220, 120), shirt=(236, 236, 244), pants=(0, 0, 0),
         boots=(0, 0, 0), robe=True, hood=(210, 210, 226)),
    # 4 fazendeiro
    dict(skin=(226, 176, 130), hair=(100, 70, 40), shirt=(200, 170, 80), pants=(70, 90, 140),
         boots=(100, 70, 40), hat=(220, 190, 110)),
    # 5 cacadora
    dict(skin=(236, 190, 150), hair=(50, 40, 36), shirt=(70, 110, 60), pants=(90, 70, 50),
         boots=(80, 56, 36), hood=(60, 100, 56)),
    # 6 guarda
    dict(skin=(230, 186, 146), hair=(90, 60, 40), shirt=(150, 156, 170), pants=(80, 80, 96),
         boots=(60, 60, 70), hat=(130, 136, 150), belt=(180, 40, 40)),
    # 7 crianca
    dict(skin=(246, 206, 170), hair=(230, 180, 80), shirt=(220, 90, 80), pants=(60, 90, 150),
         boots=(120, 80, 50)),
    # 8 espirito do rei
    dict(skin=(200, 220, 255), hair=(220, 230, 255), shirt=(120, 140, 220), pants=(0, 0, 0),
         boots=(0, 0, 0), robe=True, beard=(230, 240, 255), hat=(240, 210, 90), ghost=True),
]


def build_hero():
    sheet = new(16 * 5, 24 * 4)
    steps = [0, -1, 0, 1]
    for d in range(4):
        for c, s in enumerate(steps):
            sheet.alpha_composite(frame_image(HERO, d, s), (c * 16, d * 24))
        sheet.alpha_composite(frame_image(HERO, d, 0, attack=True, sword=True), (4 * 16, d * 24))
    sheet.save(os.path.join(SPRITES, "hero.png"))


def build_npcs():
    sheet = new(16 * 8, 24 * len(NPCS))
    for row, pal in enumerate(NPCS):
        for d in range(4):
            sheet.alpha_composite(frame_image(pal, d, 0), ((d * 2) * 16, row * 24))
            sheet.alpha_composite(frame_image(pal, d, 1 if d % 2 == 0 else -1), ((d * 2 + 1) * 16, row * 24))
    sheet.save(os.path.join(SPRITES, "npcs.png"))


# ------------------------------------------------------------------
# Inimigos 16x16 (virados para a direita), 4 quadros por linha
# ------------------------------------------------------------------
def build_enemies():
    sheet = new(16 * 4, 16 * 5)

    # 0 slime
    for f in range(4):
        t = new(16, 16)
        squash = [0, 1, 0, -1][f]
        ellipse(t, 8, 11 + squash * 0.5, 6 + squash, 4.5 - squash, (90, 200, 90))
        ellipse(t, 6, 9, 2, 1.5, (170, 240, 160))
        px(t, 9, 10, (20, 40, 20))
        px(t, 11, 10, (20, 40, 20))
        outline(t, (24, 60, 30, 255))
        sheet.alpha_composite(t, (f * 16, 0))

    # 1 lobo
    for f in range(4):
        t = new(16, 16)
        leg = [0, 1, 0, -1][f]
        rect(t, 2, 6, 10, 5, (130, 130, 140))
        rect(t, 3, 6, 8, 2, (160, 160, 170))
        rect(t, 10, 3, 5, 5, (130, 130, 140))
        px(t, 11, 2, (110, 110, 120))
        px(t, 13, 2, (110, 110, 120))
        px(t, 13, 4, (240, 200, 40))
        rect(t, 15, 6, 1, 2, (60, 60, 64))
        rect(t, 0, 5, 3, 2, (150, 150, 160))
        rect(t, 3 + leg, 11, 2, 3, (110, 110, 120))
        rect(t, 9 - leg, 11, 2, 3, (110, 110, 120))
        outline(t)
        sheet.alpha_composite(t, (f * 16, 16))

    # 2 morcego
    for f in range(4):
        t = new(16, 16)
        flap = [0, -2, 0, 2][f]
        ellipse(t, 8, 8, 3, 3, (110, 70, 140))
        for side in (-1, 1):
            for k in range(5):
                rect(t, 8 + side * (3 + k), 7 + flap * (k / 5.0) + (k // 2), 1, 3 - k // 2, (90, 56, 120))
        px(t, 7, 7, (250, 80, 80))
        px(t, 9, 7, (250, 80, 80))
        outline(t)
        sheet.alpha_composite(t, (f * 16, 32))

    # 3 esqueleto
    for f in range(4):
        t = new(16, 16)
        leg = [0, 1, 0, -1][f]
        bone = (230, 226, 210)
        ellipse(t, 8, 3.5, 3.5, 3, bone)
        px(t, 7, 3, (30, 20, 20))
        px(t, 10, 3, (30, 20, 20))
        rect(t, 7, 6, 3, 1, bone)
        rect(t, 6, 7, 5, 4, bone)
        rect(t, 7, 8, 3, 1, (120, 110, 100))
        rect(t, 4, 7, 1, 4, bone)
        rect(t, 12, 6, 1, 6, (160, 160, 170))  # espada
        rect(t, 6 + leg, 11, 1, 4, bone)
        rect(t, 10 - leg, 11, 1, 4, bone)
        outline(t)
        sheet.alpha_composite(t, (f * 16, 48))

    # 4 goblin
    for f in range(4):
        t = new(16, 16)
        leg = [0, 1, 0, -1][f]
        green = (110, 170, 70)
        ellipse(t, 8, 5, 4, 3.5, green)
        rect(t, 2, 4, 3, 1, green)
        rect(t, 12, 4, 3, 1, green)
        px(t, 7, 5, (250, 220, 40))
        px(t, 10, 5, (250, 220, 40))
        rect(t, 5, 8, 7, 4, (130, 90, 50))
        rect(t, 13, 6, 2, 6, (120, 84, 50))  # porrete
        rect(t, 6 + leg, 12, 2, 3, green)
        rect(t, 9 - leg, 12, 2, 3, green)
        outline(t)
        sheet.alpha_composite(t, (f * 16, 64))

    sheet.save(os.path.join(SPRITES, "enemies.png"))


def build_boss():
    sheet = new(32 * 4, 32)
    for f in range(4):
        t = new(32, 32)
        bob = [0, 1, 0, -1][f]
        # capa
        for row in range(18):
            half = 7 + row // 3
            rect(t, 16 - half, 11 + row + bob, half * 2, 1, (60, 20, 70) if row % 6 else (80, 30, 90))
        # armadura
        rect(t, 10, 11 + bob, 12, 12, (50, 50, 64))
        rect(t, 11, 12 + bob, 10, 4, (80, 80, 100))
        rect(t, 15, 16 + bob, 2, 7, (150, 40, 60))
        # ombreiras
        ellipse(t, 9, 12 + bob, 3, 2.5, (70, 70, 90))
        ellipse(t, 23, 12 + bob, 3, 2.5, (70, 70, 90))
        # elmo
        ellipse(t, 16, 7 + bob, 5, 5, (60, 60, 76))
        rect(t, 13, 7 + bob, 6, 2, (20, 10, 20))
        px(t, 14, 7 + bob, (255, 60, 60))
        px(t, 17, 7 + bob, (255, 60, 60))
        # coroa
        for x in (11, 14, 17, 20):
            rect(t, x, 1 + bob, 2, 3, (220, 180, 60))
        rect(t, 11, 3 + bob, 11, 1, (220, 180, 60))
        # espada
        rect(t, 26, 6 + bob, 2, 16, (170, 170, 190))
        rect(t, 24, 20 + bob, 6, 2, (120, 40, 140))
        outline(t)
        sheet.alpha_composite(t, (f * 32, 0))
    sheet.save(os.path.join(SPRITES, "boss.png"))


# ------------------------------------------------------------------
# Icones de itens 16x16 (ordem = ItemId - 1)
# ------------------------------------------------------------------
def potion(color, big=False):
    t = new(16, 16)
    w = 5 if big else 4
    ellipse(t, 8, 10, w, w, color)
    ellipse(t, 6.5, 8.5, 1.3, 1.3, shade(color, 1.6))
    rect(t, 7, 3, 3, 3, (200, 220, 230))
    rect(t, 6, 2, 5, 1, (140, 100, 60))
    outline(t)
    return t


def sword(blade, hilt, length=11):
    t = new(16, 16)
    for k in range(length):
        px(t, 3 + k, 12 - k, blade)
        px(t, 4 + k, 12 - k, shade(blade, 0.75))
    rect(t, 2, 11, 4, 1, hilt)
    rect(t, 4, 9, 1, 4, hilt)
    px(t, 2, 13, (120, 80, 40))
    px(t, 1, 14, (120, 80, 40))
    outline(t)
    return t


def armor(color):
    t = new(16, 16)
    rect(t, 4, 3, 8, 10, color)
    rect(t, 2, 3, 3, 4, shade(color, 0.85))
    rect(t, 11, 3, 3, 4, shade(color, 0.85))
    rect(t, 7, 3, 2, 2, (0, 0, 0, 0))
    rect(t, 5, 6, 6, 1, shade(color, 0.7))
    outline(t)
    return t


def shield(color, rim):
    t = new(16, 16)
    ellipse(t, 8, 8, 5.5, 6.5, rim)
    ellipse(t, 8, 8, 4, 5, color)
    rect(t, 7, 4, 2, 8, rim)
    outline(t)
    return t


def build_items():
    icons = []
    icons.append(potion((220, 50, 60)))                 # pocao
    icons.append(potion((240, 70, 110), big=True))      # super pocao
    icons.append(potion((60, 110, 230)))                # eter
    t = new(16, 16)                                     # erva
    ellipse(t, 6, 8, 3, 5, (80, 180, 70))
    ellipse(t, 10, 7, 3, 4.5, (100, 200, 80))
    rect(t, 8, 10, 1, 5, (70, 120, 50))
    outline(t)
    icons.append(t)
    icons.append(sword((176, 130, 80), (110, 70, 40), 9))    # espada de madeira
    icons.append(sword((200, 200, 212), (120, 80, 40)))      # ferro
    icons.append(sword((150, 200, 240), (60, 60, 90), 12))   # aco
    icons.append(sword((250, 220, 110), (130, 40, 160), 12))  # lendaria
    icons.append(armor((200, 190, 160)))                # roupa
    icons.append(armor((150, 100, 60)))                 # couro
    icons.append(armor((170, 176, 190)))                # cota
    icons.append(shield((150, 104, 60), (110, 76, 44)))  # escudo madeira
    icons.append(shield((170, 176, 196), (110, 116, 136)))  # escudo ferro
    t = new(16, 16)                                     # anel
    ellipse(t, 8, 9, 4.5, 4.5, (230, 190, 60))
    ellipse(t, 8, 9, 2.5, 2.5, (0, 0, 0, 0))
    ellipse(t, 8, 4.5, 2, 2, (230, 60, 60))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # amuleto
    for a in range(0, 180, 12):
        px(t, 8 + 5 * math.cos(math.radians(a + 180)), 6 + 4 * math.sin(math.radians(a + 180)), (200, 180, 90))
    ellipse(t, 8, 10, 3.5, 3.5, (80, 140, 240))
    ellipse(t, 7, 9, 1, 1, (200, 230, 255))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # gel
    ellipse(t, 8, 10, 5, 3.5, (120, 220, 110))
    ellipse(t, 6.5, 9, 1.5, 1, (200, 255, 200))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # pele de lobo
    ellipse(t, 8, 8, 6, 5, (150, 150, 160))
    ellipse(t, 8, 8, 4, 3, (180, 180, 190))
    rect(t, 2, 4, 2, 2, (130, 130, 140))
    rect(t, 12, 4, 2, 2, (130, 130, 140))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # asa de morcego
    for k in range(10):
        rect(t, 3 + k, 5 + (k % 3), 1, 7 - k // 2, (110, 70, 140))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # osso
    rect(t, 4, 7, 8, 2, (230, 226, 210))
    ellipse(t, 3.5, 6.5, 1.8, 1.8, (230, 226, 210))
    ellipse(t, 3.5, 9.5, 1.8, 1.8, (230, 226, 210))
    ellipse(t, 12.5, 6.5, 1.8, 1.8, (230, 226, 210))
    ellipse(t, 12.5, 9.5, 1.8, 1.8, (230, 226, 210))
    outline(t)
    icons.append(t)
    t = new(16, 16)                                     # cristal de eldoria
    for row in range(12):
        half = row + 1 if row < 5 else 11 - row
        rect(t, 8 - half // 2 - 1, 2 + row, half + 1, 1, (120, 220, 255) if row % 3 else (220, 250, 255))
    outline(t, (30, 70, 120, 255))
    icons.append(t)

    sheet = new(16 * 16, 16 * 2)
    for i, ic in enumerate(icons):
        sheet.alpha_composite(ic, ((i % 16) * 16, (i // 16) * 16))
    sheet.save(os.path.join(SPRITES, "items.png"))


# ------------------------------------------------------------------
# Efeitos 16x16
# linha 0: corte(0-2) bola de fogo(3-4) orbe sombrio(5-6) osso(7)
# linha 1: faisca(0-2) fumaca(3-6) moeda(7) sombra(8)
# ------------------------------------------------------------------
def build_effects():
    sheet = new(16 * 9, 32)
    for f in range(3):
        t = new(16, 16)
        start, end = -70 + f * 30, 10 + f * 30
        for a in range(start, end, 3):
            for r in range(9, 13):
                alpha = 255 - (12 - r) * 40
                px(t, 2 + r * math.cos(math.radians(a)), 8 + r * math.sin(math.radians(a)), (255, 255, 230, alpha))
        sheet.alpha_composite(t, (f * 16, 0))
    for f in range(2):
        t = new(16, 16)
        ellipse(t, 9, 8, 4 + f * 0.5, 3.5, (240, 110, 30))
        ellipse(t, 10, 8, 2.5, 2, (255, 220, 90))
        ellipse(t, 4 - f, 8, 2, 1.5, (240, 80, 30, 180))
        sheet.alpha_composite(t, ((3 + f) * 16, 0))
    for f in range(2):
        t = new(16, 16)
        ellipse(t, 8, 8, 4.5 - f * 0.5, 4.5 - f * 0.5, (120, 40, 170))
        ellipse(t, 8, 8, 2.5, 2.5, (220, 140, 255))
        sheet.alpha_composite(t, ((5 + f) * 16, 0))
    t = new(16, 16)
    rect(t, 4, 7, 8, 2, (230, 226, 210))
    ellipse(t, 4, 7, 1.5, 1.5, (230, 226, 210))
    ellipse(t, 12, 9, 1.5, 1.5, (230, 226, 210))
    outline(t)
    sheet.alpha_composite(t, (7 * 16, 0))

    for f in range(3):
        t = new(16, 16)
        r = 3 + f * 2
        for a in range(0, 360, 45):
            for k in range(r - 2, r):
                px(t, 8 + k * math.cos(math.radians(a)), 8 + k * math.sin(math.radians(a)), (255, 250, 200, 255 - f * 60))
        sheet.alpha_composite(t, (f * 16, 16))
    for f in range(4):
        t = new(16, 16)
        rr = random.Random(f)
        for _ in range(6):
            ellipse(t, 8 + rr.uniform(-4, 4) * (1 + f * 0.3), 8 + rr.uniform(-4, 4) * (1 + f * 0.3),
                    2.5 - f * 0.4, 2.5 - f * 0.4, (220, 220, 230, 220 - f * 50))
        sheet.alpha_composite(t, ((3 + f) * 16, 16))
    t = new(16, 16)
    ellipse(t, 8, 8, 4, 4, (240, 200, 60))
    ellipse(t, 8, 8, 2.5, 3, (255, 230, 120))
    rect(t, 8, 6, 1, 4, (200, 150, 40))
    outline(t, (120, 80, 20, 255))
    sheet.alpha_composite(t, (7 * 16, 16))
    t = new(16, 16)
    ellipse(t, 8, 8, 6, 2.5, (0, 0, 0, 90))
    sheet.alpha_composite(t, (8 * 16, 16))
    sheet.save(os.path.join(SPRITES, "effects.png"))


# ------------------------------------------------------------------
# Icones de interface 8x8: coracao, mana, moeda, cursor, xp, espada, escudo, chave
# ------------------------------------------------------------------
def build_ui_icons():
    sheet = new(8 * 8, 8)
    pats = [
        [".##.##..", "########", "########", "########", ".######.", "..####..", "...##...", "........"],
        ["...#....", "..###...", ".#####..", "#######.", ".#####..", "..###...", "...#....", "........"],
        ["..####..", ".######.", "##.##.##", "##.##.##", "##.##.##", ".######.", "..####..", "........"],
        ["#.......", "##......", "###.....", "####....", "###.....", "##......", "#.......", "........"],
        ["...#....", "...#....", "#######.", ".#####..", "..###...", ".##.##..", "#.....#.", "........"],
        [".......#", "......#.", ".....#..", "#..##...", ".###....", "..#.....", ".#.#....", "#......."],
        ["########", "#......#", "#......#", "#......#", ".#....#.", "..#..#..", "...##...", "........"],
        [".##.....", "#..#....", "#..#####", ".##..#.#", "........", "........", "........", "........"],
    ]
    colors = [(230, 60, 70), (80, 140, 250), (240, 200, 60), (250, 240, 200),
              (120, 230, 120), (210, 210, 220), (170, 176, 196), (240, 200, 60)]
    for i, (pat, col) in enumerate(zip(pats, colors)):
        for y, row in enumerate(pat):
            for x, ch in enumerate(row):
                if ch == "#":
                    px(sheet, i * 8 + x, y, col)
    sheet.save(os.path.join(UI, "icons.png"))


# ------------------------------------------------------------------
# Fundo da tela de titulo 480x270
# ------------------------------------------------------------------
def build_title():
    rng = random.Random(7)
    w, h = 480, 270
    img = new(w, h)
    top, bottom = (24, 18, 52), (196, 96, 82)
    for y in range(h):
        k = min(1.0, y / 190)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * k) for i in range(3))
        rect(img, 0, y, w, 1, c)
    for _ in range(140):
        x, y = rng.randrange(w), rng.randrange(130)
        b = rng.randint(150, 255)
        px(img, x, y, (b, b, min(255, b + 20)))
    ellipse(img, 380, 60, 18, 18, (250, 236, 200))
    ellipse(img, 386, 56, 16, 16, shade((24, 18, 52), 1.6))

    def ridge(base_y, amp, freq, color, seed):
        r = random.Random(seed)
        ph = r.uniform(0, 6)
        for x in range(w):
            y = base_y + amp * math.sin(x * freq + ph) + amp * 0.4 * math.sin(x * freq * 2.7 + ph * 2)
            rect(img, x, int(y), 1, h - int(y), color)

    ridge(170, 22, 0.018, (70, 46, 90), 1)
    ridge(195, 16, 0.03, (52, 36, 70), 2)
    # castelo
    cx, cy = 300, 140
    rect(img, cx, cy, 60, 40, (36, 26, 50))
    for tx in (cx - 8, cx + 24, cx + 58):
        rect(img, tx, cy - 26, 12, 66, (36, 26, 50))
        for k in range(0, 12, 4):
            rect(img, tx + k, cy - 30, 2, 4, (36, 26, 50))
        rect(img, tx + 5, cy - 16, 2, 3, (250, 200, 90))
    rect(img, cx + 27, cy - 50, 6, 24, (36, 26, 50))
    rect(img, cx + 33, cy - 50, 8, 5, (180, 40, 60))
    ridge(225, 10, 0.05, (28, 40, 40), 3)
    for x in range(-10, w, 14):
        hh = rng.randint(30, 55)
        for row in range(hh):
            half = 1 + row // 3
            rect(img, x + 7 - half, h - hh + row, half * 2, 1, (18, 30, 28))
    img.save(os.path.join(UI, "title.png"))


def main():
    os.makedirs(SPRITES, exist_ok=True)
    os.makedirs(UI, exist_ok=True)
    build_tileset()
    build_hero()
    build_npcs()
    build_enemies()
    build_boss()
    build_items()
    build_effects()
    build_ui_icons()
    build_title()
    print("Sprites gerados em", SPRITES, "e", UI)


if __name__ == "__main__":
    main()

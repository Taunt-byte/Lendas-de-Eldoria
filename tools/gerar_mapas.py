#!/usr/bin/env python3
"""
Lendas de Eldoria - gerador dos mapas (.map) em assets/maps.

Formato do arquivo:
  name=Nome do mapa
  size=LARGURA ALTURA
  music=chave_musica
  ambient=0..255           (escuridao; 0 = dia claro)
  start=X Y                (tile inicial padrao)
  [ground]                 (ALTURA linhas com LARGURA caracteres)
  [objects]                (idem; '.' = vazio)
  [entities]
  warp X Y L A MAPA TX TY DIRECAO [MISSAO_NECESSARIA]
  npc CHAVE X Y
  enemy CHAVE X Y
  chest X Y ITEM QTD FLAG
  sign X Y texto livre...

Uso: python tools/gerar_mapas.py
"""
import math
import os
import random

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "maps")

SOLID_OBJECTS = set("TtbrWCHRFSLXPBOGYUK")


class Map:
    def __init__(self, key, name, w, h, ground=".", obj=".", music="vila", ambient=0):
        self.key, self.name, self.w, self.h = key, name, w, h
        self.music, self.ambient = music, ambient
        self.ground = [[ground] * w for _ in range(h)]
        self.obj = [[obj] * w for _ in range(h)]
        self.entities = []
        self.start = (w // 2, h // 2)

    def inside(self, x, y):
        return 0 <= x < self.w and 0 <= y < self.h

    def g(self, x, y, c):
        if self.inside(x, y):
            self.ground[y][x] = c

    def o(self, x, y, c):
        if self.inside(x, y):
            self.obj[y][x] = c

    def fill_g(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.g(xx, yy, c)

    def fill_o(self, x, y, w, h, c):
        for yy in range(y, y + h):
            for xx in range(x, x + w):
                self.o(xx, yy, c)

    def walkable(self, x, y):
        return (self.inside(x, y) and self.obj[y][x] not in SOLID_OBJECTS
                and self.ground[y][x] not in "~l ")

    def add(self, line):
        self.entities.append(line)

    def save(self):
        path = os.path.join(OUT, self.key + ".map")
        with open(path, "w", encoding="utf-8", newline="\n") as f:
            f.write(f"# Gerado por tools/gerar_mapas.py\n")
            f.write(f"name={self.name}\n")
            f.write(f"size={self.w} {self.h}\n")
            f.write(f"music={self.music}\n")
            f.write(f"ambient={self.ambient}\n")
            f.write(f"start={self.start[0]} {self.start[1]}\n")
            f.write("[ground]\n")
            for row in self.ground:
                f.write("".join(row) + "\n")
            f.write("[objects]\n")
            for row in self.obj:
                f.write("".join(row) + "\n")
            f.write("[entities]\n")
            for e in self.entities:
                f.write(e + "\n")
        print("  ", path)


def scatter_ground(m, rng, chars, chance):
    for y in range(m.h):
        for x in range(m.w):
            if m.ground[y][x] in ".d" and rng.random() < chance:
                m.ground[y][x] = rng.choice(chars)


def place_enemies(m, rng, key, count, area):
    x0, y0, w, h = area
    placed, tries = 0, 0
    while placed < count and tries < 500:
        tries += 1
        x, y = rng.randrange(x0, x0 + w), rng.randrange(y0, y0 + h)
        if m.walkable(x, y) and m.walkable(x + 1, y) and m.walkable(x, y + 1):
            m.add(f"enemy {key} {x} {y}")
            placed += 1


# ------------------------------------------------------------------
# VILA DE AURORA
# ------------------------------------------------------------------
def vila():
    rng = random.Random(1)
    m = Map("vila", "Vila de Aurora", 56, 40, music="vila")
    scatter_ground(m, rng, ",,,\"", 0.25)

    # bordas de arvores com saida a leste
    for y in range(m.h):
        for x in range(m.w):
            if x < 2 or y < 2 or x >= m.w - 2 or y >= m.h - 2:
                m.o(x, y, rng.choice("TTt"))
    for y in range(17, 22):
        m.fill_o(m.w - 2, y, 2, 1, ".")

    # estrada principal e praca
    m.fill_g(20, 18, m.w - 20, 3, ":")
    m.fill_g(20, 12, 15, 15, "_")
    m.o(27, 14, "U")  # poco

    def house(x, y, w, h, door):
        m.fill_o(x, y, w, h - 2, "R")
        m.fill_o(x, y + h - 2, w, 2, "H")
        for k in range(1, w - 1, 3):
            m.o(x + k, y + h - 2, "O")
        m.o(x + door, y + h - 1, "D")
        return (x + door, y + h)

    doors = [house(6, 4, 9, 6, 4),      # anciao
             house(38, 4, 8, 6, 3),     # loja
             house(6, 26, 9, 6, 4),     # ferreiro
             house(38, 26, 9, 6, 4)]    # capela
    # caminhos: casas de cima descem ate a estrada; as de baixo usam a rua y=32
    for dx, dy in doors:
        if dy < 18:
            m.fill_g(dx, dy, 1, 18 - dy, ":")
            lo, hi = sorted((dx, 27))
            m.fill_g(lo, 18, hi - lo + 1, 1, ":")
    m.fill_g(10, 32, 33, 1, ":")
    m.fill_g(27, 26, 1, 7, ":")

    # plantacao com cerca (oeste)
    m.fill_g(4, 14, 9, 5, "h")
    for x in range(3, 14):
        m.o(x, 13, "F")
        m.o(x, 19, "F")
    for y in range(13, 20):
        m.o(3, y, "F")
        m.o(13, y, "F")
    m.o(13, 16, ".")  # porteira

    # cemiterio da capela
    for gx in (48, 50, 52):
        m.o(gx, 28, "G")

    # lago
    for y in range(32, 39):
        for x in range(44, 55):
            d = ((x - 50) / 3.6) ** 2 + ((y - 35) / 2.3) ** 2
            if d < 1.0:
                m.g(x, y, "~")
            elif d < 1.6:
                m.g(x, y, "s")

    # decoracao
    for (x, y) in ((44, 10), (45, 10), (47, 9), (16, 30), (17, 30), (16, 31)):
        m.o(x, y, rng.choice("BK"))
    for _ in range(18):
        x, y = rng.randrange(3, m.w - 3), rng.randrange(3, m.h - 3)
        if m.obj[y][x] == "." and m.ground[y][x] in ".,\"":
            m.o(x, y, rng.choice("bbm"))

    m.o(36, 17, "S")
    m.add("sign 36 17 Vila de Aurora. A leste: Floresta Sombria.")
    m.o(30, 12, "S")
    m.add("sign 30 12 Praca da Vila. O poco foi cavado pelos primeiros herois de Eldoria.")

    m.start = (27, 21)
    m.add("warp 55 17 1 5 floresta 2 25 right")

    m.add("npc anciao 11 11")
    m.add("npc mercadora 42 11")
    m.add("npc ferreiro 12 33")
    m.add("npc sacerdotisa 44 33")
    m.add("npc fazendeiro 15 16")
    m.add("npc cacadora 48 16")
    m.add("npc guarda 52 22")
    m.add("npc crianca 24 23")
    m.add("chest 4 36 erva 3 1")
    return m


# ------------------------------------------------------------------
# FLORESTA SOMBRIA
# ------------------------------------------------------------------
def floresta():
    rng = random.Random(2)
    m = Map("floresta", "Floresta Sombria", 72, 52, ground="d", music="floresta")
    scatter_ground(m, rng, ".,,", 0.3)

    for y in range(m.h):
        for x in range(m.w):
            border = x < 2 or y < 2 or x >= m.w - 2 or y >= m.h - 2
            if border or rng.random() < 0.42:
                m.o(x, y, rng.choice("TTtt"))

    def clear_circle(cx, cy, r):
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r and 1 < x < m.w - 2 and 1 < y < m.h - 2:
                    m.o(x, y, ".")

    def path(points, width=3):
        for (x1, y1), (x2, y2) in zip(points, points[1:]):
            steps = max(abs(x2 - x1), abs(y2 - y1))
            for s in range(steps + 1):
                x = round(x1 + (x2 - x1) * s / steps)
                y = round(y1 + (y2 - y1) * s / steps)
                for yy in range(y - width // 2, y + width // 2 + 1):
                    for xx in range(x - width // 2, x + width // 2 + 1):
                        if m.inside(xx, yy):
                            m.o(xx, yy, ".")
                            m.g(xx, yy, ":")

    for c in ((18, 14, 6), (20, 38, 7), (52, 14, 6), (55, 40, 7), (36, 25, 5), (10, 25, 3)):
        clear_circle(*c)

    main = [(0, 25), (10, 25), (20, 22), (30, 25), (36, 25), (44, 28), (56, 30), (71, 31)]
    path(main)
    path([(36, 25), (35, 16), (37, 8), (36, 3)])
    path([(20, 22), (18, 14)], 1)
    path([(30, 25), (20, 38)], 1)
    path([(44, 28), (52, 14)], 1)
    path([(56, 30), (55, 40)], 1)

    # rio com ponte
    for y in range(2, m.h - 2):
        cx = 47 + int(2 * math.sin(y * 0.25))
        for x in range(cx - 1, cx + 2):
            if m.ground[y][x] == ":":
                m.g(x, y, "=")
            else:
                m.g(x, y, "~")
                m.o(x, y, ".")
    # entrada da caverna
    m.fill_o(31, 0, 11, 3, "W")
    m.fill_o(35, 1, 3, 2, ".")
    m.fill_g(35, 1, 3, 2, "c")
    m.fill_o(35, 2, 3, 1, ">")
    m.add("warp 35 1 3 2 caverna 30 41 up")
    m.o(39, 5, "S")
    m.add("sign 39 5 Caverna Cristalina. Cuidado com os morcegos!")

    # saida oeste
    m.fill_o(0, 24, 2, 3, ".")
    m.add("warp 0 24 1 3 vila 53 19 left")

    # caminho do castelo (bloqueado ate concluir 'cristal')
    m.fill_o(m.w - 2, 30, 2, 3, ".")
    m.add("warp 71 30 1 3 castelo 22 46 up cristal")
    m.o(66, 28, "S")
    m.add("sign 66 28 Castelo Sombrio. Uma barreira magica fecha o caminho. Apenas o Cristal de Eldoria pode rompe-la.")

    # decoracao
    for _ in range(40):
        x, y = rng.randrange(2, m.w - 2), rng.randrange(2, m.h - 2)
        if m.obj[y][x] == "." and m.ground[y][x] in "d.,":
            m.o(x, y, rng.choice("mmbr"))

    m.o(18, 11, ".")
    m.add("chest 18 11 super_pocao 2 2")
    m.o(58, 44, ".")
    m.add("chest 58 44 armadura_couro 1 3")
    m.o(52, 11, ".")
    m.add("chest 52 11 pocao 3 4")

    place_enemies(m, rng, "slime", 6, (12, 8, 14, 12))
    place_enemies(m, rng, "slime", 5, (14, 32, 14, 12))
    place_enemies(m, rng, "lobo", 3, (47, 34, 14, 12))
    place_enemies(m, rng, "lobo", 3, (46, 9, 12, 10))
    place_enemies(m, rng, "goblin", 3, (50, 26, 14, 8))
    place_enemies(m, rng, "slime", 2, (30, 20, 10, 8))
    m.start = (3, 25)
    return m


# ------------------------------------------------------------------
# CAVERNA CRISTALINA
# ------------------------------------------------------------------
def caverna():
    rng = random.Random(3)
    m = Map("caverna", "Caverna Cristalina", 60, 46, ground="c", obj="W", music="caverna", ambient=110)

    rooms = {
        "entrada": (25, 36, 11, 8),
        "oeste": (8, 29, 13, 9),
        "lago": (40, 29, 14, 10),
        "ossario": (5, 11, 14, 11),
        "centro": (23, 17, 14, 10),
        "cristal": (42, 6, 13, 12),
        "norte": (21, 3, 12, 8),
    }

    def carve(x, y, w, h):
        m.fill_o(x, y, w, h, ".")

    def corridor(a, b):
        ax, ay, aw, ah = rooms[a]
        bx, by, bw, bh = rooms[b]
        x1, y1 = ax + aw // 2, ay + ah // 2
        x2, y2 = bx + bw // 2, by + bh // 2
        for x in range(min(x1, x2), max(x1, x2) + 1):
            carve(x, y1 - 1, 1, 3)
        for y in range(min(y1, y2), max(y1, y2) + 1):
            carve(x2 - 1, y, 3, 1)

    for r in rooms.values():
        carve(*r)
    for a, b in (("entrada", "oeste"), ("entrada", "lago"), ("entrada", "centro"),
                 ("centro", "ossario"), ("centro", "norte"), ("lago", "cristal"), ("norte", "cristal")):
        corridor(a, b)

    # saida (escada)
    m.fill_o(29, 43, 3, 2, ".")
    m.fill_o(29, 44, 3, 1, ">")
    m.add("warp 29 44 3 1 floresta 36 4 down")
    m.start = (30, 41)

    # agua no lago
    for y in range(31, 37):
        for x in range(44, 51):
            if ((x - 47) / 3.5) ** 2 + ((y - 34) / 2.6) ** 2 < 1:
                m.g(x, y, "~")

    def decorate(room, chars, count):
        x0, y0, w, h = rooms[room]
        for _ in range(count):
            x, y = rng.randrange(x0 + 1, x0 + w - 1), rng.randrange(y0 + 1, y0 + h - 1)
            if m.obj[y][x] == "." and m.ground[y][x] == "c":
                m.o(x, y, rng.choice(chars))

    decorate("oeste", "Xxw", 6)
    decorate("lago", "kX", 5)
    decorate("ossario", "xxXw", 9)
    decorate("centro", "Xk", 5)
    decorate("cristal", "kkk", 8)
    decorate("norte", "xXw", 5)

    m.add("chest 48 8 cristal 1 10")
    m.add("chest 7 13 eter 2 11")
    m.add("chest 31 4 escudo_ferro 1 12")
    for x, y in ((48, 8), (7, 13), (31, 4)):
        m.o(x, y, ".")

    place_enemies(m, rng, "morcego", 3, rooms["oeste"])
    place_enemies(m, rng, "morcego", 3, rooms["lago"])
    place_enemies(m, rng, "morcego", 2, rooms["centro"])
    place_enemies(m, rng, "esqueleto", 3, rooms["ossario"])
    place_enemies(m, rng, "esqueleto", 3, rooms["cristal"])
    place_enemies(m, rng, "esqueleto", 2, rooms["norte"])
    place_enemies(m, rng, "slime", 2, rooms["entrada"])
    return m


# ------------------------------------------------------------------
# CASTELO SOMBRIO
# ------------------------------------------------------------------
def castelo():
    rng = random.Random(4)
    m = Map("castelo", "Castelo Sombrio", 44, 50, ground="f", obj="C", music="castelo", ambient=80)

    def carve(x, y, w, h):
        m.fill_o(x, y, w, h, ".")

    carve(15, 38, 15, 10)     # salao de entrada
    carve(20, 30, 5, 8)       # corredor
    carve(6, 22, 33, 8)       # salao central
    carve(2, 9, 9, 11)        # sala oeste (tesouro)
    carve(34, 9, 8, 11)       # sala leste
    carve(5, 19, 3, 3)        # liga oeste
    carve(37, 19, 3, 3)       # liga leste
    carve(20, 18, 5, 4)       # liga trono
    carve(11, 2, 23, 16)      # sala do trono

    # porta de saida
    m.fill_o(21, 48, 3, 2, ".")
    m.add("warp 21 49 3 1 floresta 68 31 left")
    m.start = (22, 46)

    # tapete
    m.fill_g(21, 3, 3, 46, "p")
    m.o(22, 3, "Y")

    # pilares
    for y in (6, 10, 14):
        m.o(15, y, "P")
        m.o(29, y, "P")
    for x in (10, 16, 28, 34):
        m.o(x, 24, "P")
        m.o(x, 27, "P")

    # tochas nas paredes de cima de cada sala
    for (x, y) in ((14, 1), (20, 1), (25, 1), (31, 1), (17, 37), (27, 37), (9, 21), (35, 21),
                   (4, 8), (38, 8)):
        if m.obj[y][x] == "C":
            m.o(x, y, "L")

    # lava decorativa
    m.fill_g(12, 15, 2, 2, "l")
    m.fill_g(31, 15, 2, 2, "l")

    # decoracao
    for _ in range(14):
        x, y = rng.randrange(1, m.w - 1), rng.randrange(1, m.h - 1)
        if m.obj[y][x] == "." and m.ground[y][x] == "f" and abs(x - 22) > 2:
            m.o(x, y, rng.choice("BxKw"))

    m.add("chest 4 11 lamina_eldoria 1 20")
    m.add("chest 39 11 super_pocao 3 21")
    m.add("chest 39 17 amuleto_mago 1 22")
    for x, y in ((4, 11), (39, 11), (39, 17)):
        m.o(x, y, ".")

    m.add("npc espirito 18 42")
    m.add("enemy rei_sombrio 21 7")

    place_enemies(m, rng, "esqueleto", 3, (15, 38, 15, 7))
    place_enemies(m, rng, "esqueleto", 3, (6, 22, 33, 8))
    place_enemies(m, rng, "goblin", 3, (6, 22, 33, 8))
    place_enemies(m, rng, "morcego", 2, (2, 9, 9, 11))
    place_enemies(m, rng, "esqueleto", 2, (34, 9, 8, 11))
    return m


def main():
    os.makedirs(OUT, exist_ok=True)
    print("Gerando mapas:")
    for builder in (vila, floresta, caverna, castelo):
        builder().save()


if __name__ == "__main__":
    main()

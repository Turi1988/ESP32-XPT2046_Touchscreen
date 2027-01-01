#!/usr/bin/env python3
"""Erzeugt Turino-Sprites als RGB565-Rohdateien.

Format: uint16 LE Breite, uint16 LE Hoehe, dann RGB565 LE, zeilenweise.
32x32, Magenta (255,0,255) = transparent (0xF81F).
Ziel: SD-Karte/texturen/turino/textures/ und Menue-Icon texturen/icons/turino.bmp
"""
import os
import random
import struct
try:
    from PIL import Image, ImageDraw
except ImportError:
    Image = None
    ImageDraw = None

MAG = (255, 0, 255)
S = 32

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "sd"))
OUT = os.path.join(ROOT, "texturen", "turino", "textures")
ICON = os.path.join(ROOT, "texturen", "icons", "turino.bmp")
SHEET = os.path.join(ROOT, "texturen", "turino", "textures", "turino_sprites.png")

def rgb565(c):
    r, g, b = c
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)

def blank(c=MAG):
    return [[c for _ in range(S)] for _ in range(S)]

def setp(im, x, y, c):
    if 0 <= x < S and 0 <= y < S and c is not None:
        im[y][x] = c

def rect(im, x, y, w, h, c):
    for j in range(h):
        for i in range(w):
            setp(im, x + i, y + j, c)

def ellipse(im, cx, cy, rx, ry, c):
    if rx < 1 or ry < 1:
        return
    for y in range(-ry, ry + 1):
        for x in range(-rx, rx + 1):
            if x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry:
                setp(im, cx + x, cy + y, c)

def disc(im, cx, cy, r, c):
    ellipse(im, cx, cy, r, r, c)

def outline(im, col=(36, 28, 24)):
    mark = []
    for y in range(S):
        for x in range(S):
            if im[y][x] == MAG:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < S and 0 <= ny < S and im[ny][nx] == MAG:
                    mark.append((nx, ny))
    for x, y in mark:
        im[y][x] = col

def save_raw(im, name):
    path = os.path.join(OUT, name + ".raw")
    data = bytearray()
    data += struct.pack("<HH", S, S)
    for y in range(S):
        for x in range(S):
            data += struct.pack("<H", rgb565(im[y][x]))
    with open(path, "wb") as f:
        f.write(data)
    return im

def to_image(im, scale=1):
    img = Image.new("RGB", (S * scale, S * scale))
    px = img.load()
    for y in range(S):
        for x in range(S):
            c = im[y][x]
            for dy in range(scale):
                for dx in range(scale):
                    px[x * scale + dx, y * scale + dy] = c
    return img

# ---- Boeden (opak) ----
def boden(kind):
    rnd = random.Random(kind)
    if kind == "gras":
        base, a, b = (68, 148, 58), (46, 112, 44), (118, 186, 82)
    elif kind == "erde":
        base, a, b = (150, 104, 62), (112, 74, 40), (176, 128, 80)
    elif kind == "pflug":
        base, a, b = (128, 86, 48), (78, 48, 28), (160, 112, 66)
    elif kind == "nass":
        base, a, b = (72, 58, 40), (46, 78, 96), (96, 80, 54)
    elif kind == "wasser":
        base, a, b = (48, 118, 188), (28, 78, 150), (156, 206, 232)
    else:
        base, a, b = (176, 154, 102), (132, 112, 72), (206, 186, 132)
    im = blank(base)
    for y in range(S):
        for x in range(S):
            h = (x * 13 + y * 29 + x * y) & 15
            if kind in ("pflug", "nass"):
                if y % 6 == 2:
                    setp(im, x, y, a)
                elif h == 1:
                    setp(im, x, y, b)
            elif kind == "wasser":
                if (x + y * 2) % 9 == 0:
                    setp(im, x, y, b)
                elif h == 0:
                    setp(im, x, y, a)
            elif kind == "weg":
                if 4 < x < 28 and 4 < y < 28 and (x // 8 + y // 8) % 2 == 0 and h < 3:
                    setp(im, x, y, b)
                elif h == 0:
                    setp(im, x, y, a)
            else:
                if h == 0:
                    setp(im, x, y, a)
                elif h == 1:
                    setp(im, x, y, b)
                if kind == "gras" and h == 7 and rnd.random() < 0.35:
                    setp(im, x, y, (180, 200, 70))
    edge = (30, 40, 28)
    for i in range(S):
        setp(im, i, 31, edge)
        setp(im, 31, i, edge)
    return im

# ---- Spielfigur ----
HAUT = (244, 204, 168)
HAAR = (92, 56, 32)
SHIRT = (58, 138, 72)
HOSE = (48, 74, 148)
SCHUH = (54, 40, 30)
SCHATTEN = (36, 70, 40)

def zeichne_spieler(richtung, kanne):
    im = blank()
    dx = 2 if richtung == "e" else (-2 if richtung == "w" else 0)
    ellipse(im, 16, 28, 7, 2, SCHATTEN)
    rect(im, 12 + dx, 18, 8, 7, HOSE)
    rect(im, 12 + dx, 13, 8, 7, SHIRT)
    rect(im, 13 + dx, 24, 2, 3, SCHUH)
    rect(im, 18 + dx, 24, 2, 3, SCHUH)
    disc(im, 16 + dx, 10, 5, HAUT)
    ellipse(im, 16 + dx, 7, 5, 3, HAAR)
    if richtung == "n":
        disc(im, 16 + dx, 9, 5, HAAR)
    elif richtung == "s":
        setp(im, 14 + dx, 10, (40, 30, 30))
        setp(im, 18 + dx, 10, (40, 30, 30))
        setp(im, 16 + dx, 12, (200, 110, 100))
        setp(im, 14 + dx, 9, HAAR)
        setp(im, 18 + dx, 9, HAAR)
    elif richtung == "e":
        setp(im, 18 + dx, 10, (40, 30, 30))
        rect(im, 14 + dx, 6, 3, 4, HAAR)
    else:
        setp(im, 14 + dx, 10, (40, 30, 30))
        rect(im, 16 + dx, 6, 3, 4, HAAR)
    if kanne:
        voll = kanne == "f"
        can = (64, 146, 198) if voll else (128, 142, 150)
        cx = 7 if richtung == "w" else 22
        rect(im, cx, 16, 6, 5, can)
        rect(im, cx + 5, 17, 3, 2, (70, 78, 88))
        rect(im, cx + 1, 15, 4, 1, (90, 98, 108))
        if voll:
            rect(im, cx + 1, 17, 4, 2, (170, 214, 236))
    outline(im)
    return im

# ---- Pflanzen ----
FRUIT = {
    1: (214, 176, 52),   # Weizen
    2: (232, 198, 48),   # Mais
    3: (168, 116, 62),   # Kartoffel
    4: (232, 112, 38),   # Karotte
    5: (210, 54, 48),    # Tomate
    6: (206, 42, 54),    # Erdbeere
    7: (224, 112, 32),   # Kuerbis
    8: (92, 168, 62),    # Gras
    9: (70, 154, 52),    # Kohl
    10: (224, 202, 154), # Zwiebel
    11: (96, 182, 68),   # Salat
}
LEAF = (48, 136, 46)
LEAF2 = (92, 168, 62)

def zeichne_crop(art, stufe):
    im = blank()
    fruit = FRUIT[art]
    if stufe == 0:
        rect(im, 14, 18, 4, 2, (96, 64, 32))
        setp(im, 15, 17, (70, 48, 24))
        outline(im)
        return im
    if stufe == 1:
        rect(im, 15, 16, 2, 8, LEAF)
        setp(im, 14, 16, LEAF2)
        setp(im, 17, 17, LEAF2)
        setp(im, 13, 18, LEAF)
        outline(im)
        return im
    ellipse(im, 16, 18, 7, 5, LEAF)
    ellipse(im, 16, 16, 3, 2, LEAF2)
    if stufe >= 3:
        if art == 1:
            rect(im, 12, 8, 2, 14, fruit)
            rect(im, 16, 6, 2, 16, fruit)
            rect(im, 20, 9, 2, 13, fruit)
            setp(im, 16, 5, (240, 210, 90))
        elif art == 2:
            rect(im, 15, 6, 3, 16, LEAF2)
            rect(im, 11, 13, 4, 6, fruit)
            rect(im, 18, 11, 4, 6, fruit)
        elif art == 3:
            ellipse(im, 12, 21, 3, 2, fruit)
            ellipse(im, 19, 20, 3, 2, fruit)
        elif art == 4:
            ellipse(im, 16, 21, 3, 6, fruit)
            rect(im, 13, 10, 2, 7, LEAF2)
            rect(im, 17, 9, 2, 8, LEAF)
        elif art == 5:
            disc(im, 12, 18, 3, fruit)
            disc(im, 20, 20, 3, fruit)
            setp(im, 12, 14, LEAF2); setp(im, 20, 16, LEAF2)
        elif art == 6:
            disc(im, 12, 18, 3, fruit)
            disc(im, 20, 20, 3, fruit)
            for x, y in ((12, 18), (20, 20), (12, 16), (20, 18)):
                setp(im, x, y, (255, 190, 180))
        elif art == 7:
            ellipse(im, 16, 20, 8, 6, fruit)
            rect(im, 15, 14, 2, 4, (40, 110, 40))
        elif art == 8:
            rect(im, 10, 17, 2, 8, LEAF)
            rect(im, 15, 13, 2, 12, LEAF2)
            rect(im, 20, 16, 2, 9, LEAF)
        elif art == 9:
            ellipse(im, 16, 19, 8, 7, fruit)
            setp(im, 16, 19, (126, 190, 82))
        elif art == 10:
            ellipse(im, 16, 21, 5, 4, fruit)
            rect(im, 15, 15, 2, 4, LEAF)
        elif art == 11:
            ellipse(im, 16, 19, 8, 6, fruit)
            ellipse(im, 11, 17, 4, 5, LEAF2)
            ellipse(im, 21, 17, 4, 5, LEAF2)
        else:
            disc(im, 16, 18, 3, fruit)
    outline(im)
    return im

def zeichne_baum():
    im = blank()
    rect(im, 14, 18, 4, 10, (112, 74, 40))
    disc(im, 16, 14, 9, (36, 116, 44))
    disc(im, 12, 12, 4, (78, 158, 68))
    outline(im)
    return im

def zeichne_fels():
    im = blank()
    ellipse(im, 16, 19, 11, 7, (138, 142, 146))
    ellipse(im, 12, 16, 4, 3, (186, 190, 194))
    setp(im, 18, 18, (90, 94, 98))
    outline(im)
    return im

def zeichne_zaun():
    im = blank()
    rect(im, 0, 14, 32, 3, (156, 108, 60))
    rect(im, 3, 8, 3, 16, (112, 74, 40))
    rect(im, 26, 8, 3, 16, (112, 74, 40))
    rect(im, 14, 10, 3, 12, (120, 80, 44))
    outline(im, (90, 60, 30))
    return im

def zeichne_brunnen():
    im = blank()
    ellipse(im, 16, 20, 11, 8, (124, 128, 134))
    ellipse(im, 16, 20, 6, 4, (64, 140, 196))
    ellipse(im, 14, 19, 2, 1, (180, 220, 240))
    rect(im, 5, 10, 22, 3, (120, 78, 46))
    rect(im, 7, 6, 3, 8, (100, 66, 40))
    rect(im, 22, 6, 3, 8, (100, 66, 40))
    outline(im)
    return im

def zeichne_kiste():
    im = blank()
    rect(im, 6, 12, 20, 14, (170, 118, 64))
    rect(im, 6, 12, 20, 4, (120, 78, 42))
    rect(im, 14, 17, 4, 5, (80, 54, 34))
    rect(im, 8, 18, 6, 2, (140, 96, 52))
    rect(im, 18, 18, 6, 2, (140, 96, 52))
    outline(im)
    return im

def zeichne_haus(stufe):
    im = blank()
    if stufe == 1:
        dach, wand = (146, 84, 48), (176, 138, 90)
        rect(im, 7, 16, 18, 12, wand)
        rect(im, 5, 14, 22, 4, dach)
        rect(im, 9, 8, 14, 6, dach)
        rect(im, 13, 20, 6, 8, (96, 64, 36))
    elif stufe == 2:
        dach, wand = (176, 56, 48), (232, 216, 184)
        rect(im, 5, 15, 22, 13, wand)
        rect(im, 3, 13, 26, 4, dach)
        rect(im, 8, 7, 16, 6, dach)
        rect(im, 13, 20, 6, 8, (90, 58, 40))
        rect(im, 22, 8, 3, 6, (150, 150, 156))
        rect(im, 7, 17, 4, 4, (150, 196, 220))
    else:
        dach, wand = (58, 90, 164), (236, 226, 206)
        rect(im, 3, 15, 26, 13, wand)
        rect(im, 2, 12, 28, 4, dach)
        rect(im, 7, 6, 18, 6, dach)
        rect(im, 13, 20, 6, 8, (70, 48, 36))
        rect(im, 22, 6, 3, 8, (140, 140, 148))
        rect(im, 6, 17, 4, 4, (160, 200, 230))
        rect(im, 22, 17, 4, 4, (160, 200, 230))
        setp(im, 16, 5, (230, 80, 70))
    outline(im)
    return im

def zeichne_stall():
    im = blank()
    rect(im, 3, 15, 26, 13, (196, 176, 140))
    rect(im, 2, 11, 28, 5, (168, 48, 44))
    rect(im, 12, 18, 8, 10, (96, 64, 40))
    rect(im, 6, 17, 4, 3, (40, 40, 40))
    outline(im)
    return im

def zeichne_shop():
    im = blank()
    rect(im, 4, 16, 24, 12, (156, 104, 60))
    rect(im, 2, 12, 28, 5, (186, 48, 56))
    rect(im, 2, 17, 28, 2, (236, 206, 80))
    disc(im, 16, 10, 4, HAUT)
    rect(im, 13, 6, 7, 3, HAAR)
    setp(im, 15, 10, (40, 30, 30))
    setp(im, 18, 10, (40, 30, 30))
    outline(im)
    return im

def zeichne_blume():
    im = blank()
    rect(im, 15, 16, 2, 10, (46, 130, 48))
    disc(im, 16, 13, 4, (224, 72, 104))
    setp(im, 16, 13, (240, 206, 70))
    setp(im, 12, 22, LEAF)
    setp(im, 19, 21, LEAF)
    outline(im)
    return im

def zeichne_kuh(frame):
    im = blank()
    bob = 1 if frame else 0
    ellipse(im, 15, 19 + bob, 11, 7, (246, 246, 246))
    ellipse(im, 9, 16, 3, 2, (28, 28, 28))
    ellipse(im, 20, 21, 3, 2, (28, 28, 28))
    ellipse(im, 23, 16 + bob, 5, 4, (246, 246, 246))
    setp(im, 25, 16 + bob, (30, 30, 30))
    setp(im, 21, 16 + bob, (30, 30, 30))
    disc(im, 27, 18 + bob, 2, (232, 150, 160))
    if frame:
        rect(im, 6, 16, 3, 2, (246, 246, 246))
    else:
        rect(im, 5, 20, 3, 2, (246, 246, 246))
    outline(im)
    return im

def zeichne_schaf(frame):
    im = blank()
    bob = 1 if frame else 0
    ellipse(im, 15, 19 + bob, 10, 7, (250, 250, 250))
    ellipse(im, 11, 14, 4, 3, (250, 250, 250))
    ellipse(im, 19, 15, 4, 3, (250, 250, 250))
    ellipse(im, 24, 18 + bob, 4, 3, (36, 36, 36))
    setp(im, 25, 18 + bob, (250, 220, 200))
    rect(im, 10, 24, 2, 4, (36, 36, 36))
    rect(im, 18, 24, 2, 4, (36, 36, 36))
    outline(im)
    return im

def zeichne_huhn(frame):
    im = blank()
    bob = 1 if frame else 0
    ellipse(im, 15, 20 + bob, 8, 6, (238, 224, 158))
    disc(im, 21, 15 + bob, 5, (244, 232, 178))
    disc(im, 20, 9 + bob, 2, (210, 54, 48))
    setp(im, 23, 15 + bob, (34, 30, 26))
    rect(im, 25, 16 + bob, 4, 2, (226, 130, 48))
    rect(im, 11, 25 + bob, 2, 3, (196, 128, 42))
    rect(im, 18, 25 + bob, 2, 3, (196, 128, 42))
    outline(im)
    return im

def zeichne_ziege(frame):
    im = blank()
    bob = 1 if frame else 0
    ellipse(im, 15, 20 + bob, 9, 6, (214, 210, 188))
    ellipse(im, 22, 15 + bob, 5, 5, (224, 220, 198))
    rect(im, 20, 8 + bob, 2, 5, (138, 124, 92))
    rect(im, 25, 8 + bob, 2, 5, (138, 124, 92))
    setp(im, 23, 15 + bob, (34, 30, 26))
    rect(im, 10, 25 + bob, 2, 3, (68, 62, 52))
    rect(im, 18, 25 + bob, 2, 3, (68, 62, 52))
    outline(im)
    return im

def zeichne_baum_art(art, reif):
    im = blank()
    farben = ((204, 54, 48), (190, 160, 92), (196, 48, 70), (142, 70, 100))
    rect(im, 14, 18, 4, 10, (112, 74, 40))
    disc(im, 16, 13, 10, (36, 116, 44))
    disc(im, 12, 12, 5, (78, 158, 68))
    if reif:
        fruit = farben[art]
        for x, y in ((10, 14), (19, 10), (21, 17), (14, 8)):
            disc(im, x, y, 2, fruit)
    outline(im)
    return im

def zeichne_extra_obj(name):
    im = blank()
    if name == "silo":
        rect(im, 8, 9, 16, 19, (150, 164, 170)); ellipse(im, 16, 9, 8, 4, (185, 196, 198))
        rect(im, 10, 15, 12, 2, (110, 125, 135)); rect(im, 10, 22, 12, 2, (110, 125, 135))
    elif name in ("kueche", "webstuhl"):
        rect(im, 5, 14, 22, 14, (132, 88, 52)); rect(im, 3, 10, 26, 5, (188, 60, 54))
        rect(im, 12, 18, 8, 10, (238, 210, 120))
    elif name == "sprinkler":
        rect(im, 14, 12, 4, 14, (128, 160, 185)); rect(im, 8, 10, 16, 3, (160, 195, 220))
        setp(im, 8, 8, (80, 180, 240)); setp(im, 23, 8, (80, 180, 240))
    elif name == "laterne":
        rect(im, 14, 13, 4, 16, (62, 62, 68)); rect(im, 10, 5, 12, 9, (236, 205, 95))
        rect(im, 12, 7, 8, 5, (255, 240, 170))
    elif name == "bank":
        rect(im, 5, 13, 22, 5, (150, 96, 50)); rect(im, 7, 18, 18, 4, (126, 78, 40))
        rect(im, 8, 22, 3, 7, (92, 60, 38)); rect(im, 21, 22, 3, 7, (92, 60, 38))
    elif name == "stumpf":
        rect(im, 9, 16, 14, 12, (112, 72, 39)); ellipse(im, 16, 16, 7, 4, (170, 125, 75))
    elif name == "unkraut":
        rect(im, 14, 18, 3, 10, (45, 122, 48)); rect(im, 8, 14, 7, 3, (68, 148, 54)); rect(im, 17, 11, 8, 3, (72, 156, 58))
    elif name in ("hoehle", "mine"):
        ellipse(im, 16, 18, 12, 10, (92, 82, 78)); ellipse(im, 16, 18, 7, 7, (24, 20, 28))
    elif name == "bruecke":
        rect(im, 0, 9, 32, 14, (150, 104, 60)); rect(im, 0, 12, 32, 2, (194, 146, 86)); rect(im, 0, 20, 32, 2, (112, 76, 46))
    elif name == "brett":
        rect(im, 7, 9, 18, 16, (152, 100, 54)); rect(im, 10, 12, 12, 9, (235, 220, 175))
    elif name in ("schmiede", "haendler"):
        rect(im, 5, 14, 22, 14, (154, 104, 64)); rect(im, 3, 10, 26, 5, (94, 86, 120))
    elif name == "treppe":
        rect(im, 8, 4, 4, 24, (166, 120, 72)); rect(im, 20, 4, 4, 24, (166, 120, 72))
        for y in range(7, 28, 6): rect(im, 8, y, 16, 3, (210, 168, 102))
    elif name == "teich":
        ellipse(im, 16, 18, 12, 8, (50, 125, 190)); ellipse(im, 12, 16, 3, 1, (170, 220, 240))
    elif name == "pilz":
        rect(im, 14, 17, 4, 10, (230, 220, 190)); ellipse(im, 16, 15, 10, 6, (190, 65, 55))
        setp(im, 12, 14, (245, 220, 190)); setp(im, 19, 16, (245, 220, 190))
    else: # NPC
        rect(im, 11, 15, 10, 13, (92, 114, 200)); disc(im, 16, 10, 6, (230, 184, 145)); rect(im, 10, 5, 12, 3, (92, 56, 38))
    outline(im)
    return im

def main():
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(os.path.dirname(ICON), exist_ok=True)
    os.makedirs(os.path.dirname(SHEET), exist_ok=True)
    sprites = []
    def add(name, im):
        save_raw(im, name)
        sprites.append((name, im))

    for key, fn in (
        ("g_gras", "gras"), ("g_erde", "erde"), ("g_pflug", "pflug"),
        ("g_nass", "nass"), ("g_wasser", "wasser"), ("g_weg", "weg"),
    ):
        add(key, boden(fn))
    for r in "nesw":
        add("p_" + r, zeichne_spieler(r, None))
        add("p_%s_e" % r, zeichne_spieler(r, "e"))
        add("p_%s_f" % r, zeichne_spieler(r, "f"))
    for art in range(1, 12):
        for st in range(4):
            add("c%d_%d" % (art, st), zeichne_crop(art, st))
    add("baum", zeichne_baum())
    add("fels", zeichne_fels())
    add("zaun", zeichne_zaun())
    add("brunnen", zeichne_brunnen())
    add("kiste", zeichne_kiste())
    add("haus1", zeichne_haus(1))
    add("haus2", zeichne_haus(2))
    add("haus3", zeichne_haus(3))
    add("stall", zeichne_stall())
    add("shop", zeichne_shop())
    add("blume", zeichne_blume())
    add("kuh0", zeichne_kuh(0))
    add("kuh1", zeichne_kuh(1))
    add("schaf0", zeichne_schaf(0))
    add("schaf1", zeichne_schaf(1))
    add("huhn0", zeichne_huhn(0))
    add("huhn1", zeichne_huhn(1))
    add("ziege0", zeichne_ziege(0))
    add("ziege1", zeichne_ziege(1))
    for name in ("silo", "kueche", "webstuhl", "sprinkler", "laterne", "bank", "stumpf",
                 "unkraut", "hoehle", "bruecke", "brett", "schmiede", "haendler", "mine",
                 "teich", "treppe", "npc", "pilz"):
        add(name, zeichne_extra_obj(name))
    for art, name in enumerate(("apfel", "birne", "kirsche", "pflaume")):
        add("baum_" + name, zeichne_baum_art(art, False))
        add("baum_" + name + "_r", zeichne_baum_art(art, True))

    # Kontaktbogen und Menue-Icon sind optional; die Spiel-Sprites benoetigen
    # nur Python-Standardbibliothek und werden auch ohne Pillow geschrieben.
    if Image is not None:
        cols = 12
        scale = 2
        pad = 4
        label_h = 14
        cell = S * scale
        rows = (len(sprites) + cols - 1) // cols
        sheet = Image.new("RGB", (cols * (cell + pad) + pad, rows * (cell + label_h + pad) + pad), (24, 28, 26))
        draw = ImageDraw.Draw(sheet)
        for i, (name, im) in enumerate(sprites):
            r, c = divmod(i, cols)
            x = pad + c * (cell + pad)
            y = pad + r * (cell + label_h + pad)
            sheet.paste(to_image(im, scale), (x, y))
            draw.text((x, y + cell), name, fill=(230, 230, 210))
        sheet.save(SHEET)

        # Menue-Icon 40x40, 24-Bit, Magenta transparent
        icon = Image.new("RGB", (40, 40), MAG)
        d = ImageDraw.Draw(icon)
        d.ellipse((26, 4, 36, 14), fill=(240, 200, 70))
        d.rectangle((4, 22, 36, 36), fill=(64, 140, 58))
        d.polygon([(8, 22), (18, 10), (28, 22)], fill=(170, 52, 46))
        d.rectangle((10, 22, 26, 34), fill=(232, 214, 180))
        d.rectangle((16, 26, 22, 34), fill=(96, 64, 40))
        icon.save(ICON, format="BMP")

    # Kontrolle: ein Sprite zuruecklesen
    raw = open(os.path.join(OUT, "g_gras.raw"), "rb").read()
    w, h = struct.unpack_from("<HH", raw, 0)
    assert w == 32 and h == 32 and len(raw) == 4 + 2048, (w, h, len(raw))
    print("sprites", len(sprites), "bytes", len(raw), "sheet", SHEET if Image is not None else "(Pillow fehlt)")

if __name__ == "__main__":
    main()

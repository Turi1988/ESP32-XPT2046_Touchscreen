"""Erzeugt 13 Wetter-BMPs in 84 x 64 Pixeln, RGB24 mit Magenta als Farbschluessel."""
from pathlib import Path
import math
import struct

W, H, S = 84, 64, 3
INK = (38, 53, 76)
SUN = (255, 195, 54)
LIGHT = (255, 227, 128)
CLOUD = (205, 222, 237)
SHADE = (126, 158, 187)
DARK = (91, 116, 151)
RAIN = (65, 160, 247)
SNOW = (226, 246, 255)
KEY = (255, 0, 255)


class Canvas:
    def __init__(self, width=W, height=H):
        self.w, self.h = width * S, height * S
        self.p = [None] * (self.w * self.h)

    def span(self, y, x1, x2, color):
        if not 0 <= y < self.h:
            return
        a, b = max(0, x1), min(self.w - 1, x2)
        if a <= b:
            self.p[y * self.w + a:y * self.w + b + 1] = [color] * (b - a + 1)

    def ellipse(self, x, y, rx, ry, color):
        x, y, rx, ry = x*S, y*S, rx*S, ry*S
        for yy in range(max(0, math.ceil(y-ry)), min(self.h, math.floor(y+ry)+1)):
            d = rx * math.sqrt(max(0, 1 - ((yy-y)/ry)**2))
            self.span(yy, math.ceil(x-d), math.floor(x+d), color)

    def poly(self, points, color):
        pts = [(x*S, y*S) for x, y in points]
        for y in range(max(0, math.ceil(min(p[1] for p in pts))),
                       min(self.h, math.ceil(max(p[1] for p in pts)))):
            xs = []
            for (x1, y1), (x2, y2) in zip(pts, pts[1:] + pts[:1]):
                if min(y1, y2) <= y < max(y1, y2):
                    xs.append(x1 + (y-y1)*(x2-x1)/(y2-y1))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                self.span(y, math.ceil(a), math.floor(b), color)

    def line(self, x1, y1, x2, y2, width, color):
        dx, dy = x2-x1, y2-y1
        length = math.hypot(dx, dy)
        if not length:
            self.ellipse(x1, y1, width/2, width/2, color)
            return
        a, b = -dy*width/(2*length), dx*width/(2*length)
        self.poly([(x1+a,y1+b),(x2+a,y2+b),(x2-a,y2-b),(x1-a,y1-b)], color)
        self.ellipse(x1,y1,width/2,width/2,color)
        self.ellipse(x2,y2,width/2,width/2,color)

    def save(self, path):
        rows = []
        width, height = self.w // S, self.h // S
        for y in range(height):
            row = bytearray()
            for x in range(width):
                samples = [self.p[(y*S+dy)*self.w+x*S+dx]
                           for dy in range(S) for dx in range(S)]
                colors = [c for c in samples if c is not None]
                if len(colors) < (S*S+1)//2:
                    c = KEY
                else:
                    c = tuple(round(sum(v[i] for v in colors)/len(colors)) for i in range(3))
                row.extend((c[2], c[1], c[0]))
            rows.append(bytes(row) + b'\0' * ((-len(row)) % 4))
        pixels = b''.join(reversed(rows))
        header = struct.pack('<2sIHHI', b'BM', 54+len(pixels), 0, 0, 54)
        header += struct.pack('<IiiHHIIiiII', 40, width, height, 1, 24, 0, len(pixels), 2835, 2835, 0, 0)
        path.write_bytes(header + pixels)


def sun(c, x, y, r):
    for i in range(12):
        a = i * math.pi / 6
        u, v = math.cos(a), math.sin(a)
        c.line(x+u*(r+3), y+v*(r+3), x+u*(r+7), y+v*(r+7), 2.4, INK)
        c.line(x+u*(r+3), y+v*(r+3), x+u*(r+7), y+v*(r+7), 1.4, SUN)
    c.ellipse(x,y,r+1.5,r+1.5,INK)
    c.ellipse(x,y,r,r,SUN)
    c.ellipse(x-r*.28,y-r*.3,r*.48,r*.35,LIGHT)


def cloud(c, x, y, scale=1, storm=False):
    def e(dx, dy, rx, ry, col):
        c.ellipse(x+dx*scale,y+dy*scale,rx*scale,ry*scale,col)
    base = DARK if storm else CLOUD
    for dx,dy,rx,ry in [(-17,2,12,10),(-5,-6,15,14),(11,-3,14,12),(21,3,10,9)]:
        e(dx,dy,rx+1.5,ry+1.5,INK)
    for dx,dy,rx,ry in [(-17,2,12,10),(-5,-6,15,14),(11,-3,14,12),(21,3,10,9)]:
        e(dx,dy,rx,ry,base)
    e(0,6,24,5,SHADE if not storm else (108,132,165))
    e(-8,-11,6,2.4,(232,241,249) if not storm else SHADE)


def drops(c, heavy=False, mixed=False):
    xs = [20,32,44,56,68] if heavy else [27,42,57]
    for i,x in enumerate(xs):
        y = 44 + (i % 2)*4
        if mixed and i % 2 == 0:
            snowflake(c,x,y+5,4)
        else:
            c.line(x+2,y,x-2,y+7,2.8,INK)
            c.line(x+2,y,x-2,y+7,1.7,RAIN)


def snowflake(c,x,y,r):
    for a in (0, math.pi/3, 2*math.pi/3):
        u,v = math.cos(a)*r, math.sin(a)*r
        c.line(x-u,y-v,x+u,y+v,2.7,INK)
        c.line(x-u,y-v,x+u,y+v,1.5,SNOW)


def bolt(c):
    c.poly([(42,32),(32,48),(42,48),(37,61),(56,42),(46,42),(52,32)],INK)
    c.poly([(43,34),(35,46),(45,46),(41,56),(52,44),(43,44),(49,34)],SUN)


def render(name):
    c = Canvas()
    if name == 'sonnig':
        sun(c,42,32,15)
    elif name == 'klare_nacht':
        # Mond als ausgeschnittene Sichel, Sterne bleiben getrennt.
        c.ellipse(39,32,19,19,INK)
        c.ellipse(39,32,17.5,17.5,(184,199,255))
        c.ellipse(47,25,15,15,None)
        for x,y,r in [(62,12,4),(67,32,3),(20,13,3)]:
            c.line(x-r,y,x+r,y,1.6,LIGHT)
            c.line(x,y-r,x,y+r,1.6,LIGHT)
    elif name == 'teilbewoelkt':
        sun(c,29,23,10)
        cloud(c,48,40,.95)
    elif name == 'bewoelkt':
        cloud(c,29,25,.75,True)
        cloud(c,48,37,.9)
    elif name in ('regen','starkregen','schneeregen'):
        cloud(c,41,26,1, name == 'starkregen')
        drops(c,name == 'starkregen',name == 'schneeregen')
        if name == 'starkregen':
            for x in (24,43,62):
                c.line(x,54,x-3,60,1.8,RAIN)
    elif name == 'schnee':
        cloud(c,41,25)
        for x,y in [(25,48),(42,53),(59,47)]:
            snowflake(c,x,y,4.5)
    elif name == 'nebel':
        cloud(c,41,22,.95)
        for x1,x2,y in [(12,64,39),(23,73,46),(12,57,53),(32,68,59)]:
            c.line(x1,y,x2,y,3.8,INK)
            c.line(x1,y,x2,y,2.3,SHADE)
    elif name == 'wind':
        for x,y,end in [(13,22,57),(8,32,69),(19,43,52)]:
            c.line(x,y,end,y,3.8,INK)
            c.line(x,y,end,y,2.2,(130,220,211))
            c.ellipse(end,y-4,5,5,INK)
            c.ellipse(end,y-4,3.2,3.2,(130,220,211))
            c.ellipse(end-1,y-4,1.8,1.8,None)
    elif name in ('gewitter','gewitterregen'):
        cloud(c,40,25,1,True)
        if name == 'gewitterregen':
            for x in (19,29,60,70):
                c.line(x,43,x-3,51,2,RAIN)
        bolt(c)
    elif name == 'hagel':
        cloud(c,41,25,1,True)
        for x,y in [(23,46),(39,51),(56,45),(62,55),(26,57)]:
            c.ellipse(x,y,3.6,3.6,INK)
            c.ellipse(x,y,2.6,2.6,SNOW)
    return c


def main():
    out = Path(__file__).resolve().parents[2] / 'sd' / 'texturen' / 'icons' / 'wetter'
    out.mkdir(parents=True, exist_ok=True)
    names = ('sonnig','klare_nacht','teilbewoelkt','bewoelkt','regen','starkregen',
             'schnee','schneeregen','nebel','wind','gewitter','gewitterregen','hagel')
    for name in names:
        render(name).save(out / (name + '.bmp'))
    print(f'{len(names)} BMP-Dateien in {out}')


if __name__ == '__main__':
    main()

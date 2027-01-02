"""Erzeugt unkomprimierte 24-Bit-BMPs fuer TuriOS. Keine Zusatzpakete erforderlich."""
from pathlib import Path
import math
import shutil
import struct
from make_wetter_icons import Canvas

ROOT = Path(__file__).resolve().parents[2] / 'sd' / 'texturen'
INK = (35, 48, 69)
EDGE = (101, 135, 166)
WHITE = (226, 239, 251)
BLUE = (66, 157, 241)
CYAN = (75, 211, 222)
GREEN = (71, 199, 123)
RED = (239, 85, 91)
GOLD = (249, 191, 61)
PURPLE = (173, 115, 238)
GRAY = (112, 132, 154)


class Art:
    def __init__(self, w, h):
        self.c = Canvas(w, h)

    def ellipse(self, x, y, rx, ry, col):
        sx, sy = self.c.w / (32*3), self.c.h / (32*3)
        self.c.ellipse(x*sx, y*sy, rx*sx, ry*sy, col)

    def poly(self, pts, col):
        self.c.poly([(x*self.c.w/(32*3), y*self.c.h/(32*3)) for x,y in pts], col)

    def line(self, x, y, a, b, width, col):
        sx, sy = self.c.w/(32*3), self.c.h/(32*3)
        self.c.line(x*sx,y*sy,a*sx,b*sy,width*min(sx,sy),col)

    def rect(self, x, y, w, h, col):
        self.poly([(x,y),(x+w,y),(x+w,y+h),(x,y+h)],col)

    def box(self, x, y, w, h, r, col):
        self.rect(x+r,y,w-2*r,h,col)
        self.rect(x,y+r,w,h-2*r,col)
        for xx in (x+r,x+w-r):
            for yy in (y+r,y+h-r):
                self.ellipse(xx,yy,r,r,col)

    def save(self, rel):
        p = ROOT / (rel + '.bmp')
        p.parent.mkdir(parents=True, exist_ok=True)
        self.c.save(p)


def status():
    for level in range(4):
        a = Art(18,18)
        if level == 0:
            a.ellipse(16,26,2,2,RED)
            a.line(6,5,26,25,2.7,RED)
        else:
            for n,rad in enumerate((6,11,16),1):
                col = CYAN if n <= level else GRAY
                prev = None
                for j in range(13):
                    ang = math.radians(215 + j*110/12)
                    pt = (16+rad*math.cos(ang),26+rad*math.sin(ang))
                    if prev: a.line(*prev,*pt,2,col)
                    prev = pt
            a.ellipse(16,26,2.2,2.2,CYAN)
        a.save('ui/symbole/wlan_' + ('getrennt','schwach','mittel','stark')[level])
    for on in (False,True):
        a = Art(12,16)
        col = BLUE if on else GRAY
        for x,y,xx,yy in [(14,2,14,30),(14,2,25,10),(25,10,7,24),
                           (14,30,25,22),(25,22,7,8)]:
            a.line(x,y,xx,yy,2.8,col)
        if not on: a.line(4,4,28,28,2.6,RED)
        a.save('ui/symbole/bluetooth_' + ('an' if on else 'aus'))
        a = Art(12,16)
        a.poly([(5,2),(22,2),(28,8),(28,30),(5,30)],EDGE)
        a.poly([(7,4),(21,4),(26,9),(26,28),(7,28)],INK)
        for x in (11,16,21): a.line(x,6,x,11,1.8,GOLD)
        a.line(10,21,15,25,2.6,GREEN if on else RED)
        a.line(15,25,23,16 if on else 25,2.6,GREEN if on else RED)
        a.save('ui/symbole/sd_status_' + ('bereit' if on else 'fehler'))
        a = Art(16,16)
        col = CYAN if on else GRAY
        a.ellipse(16,16,13,13,col); a.ellipse(16,16,10.5,10.5,INK)
        a.line(8,15,23,15,2.5,col); a.line(23,15,19,10,2.5,col)
        a.line(24,20,10,20,2.5,col)
        a.save('ui/symbole/ota_status_' + ('bereit' if on else 'inaktiv'))
    for level in range(5):
        a = Art(16,12)
        a.box(1,6,26,20,3,EDGE); a.box(3,8,22,16,2,INK)
        a.rect(27,12,4,8,EDGE)
        if level: a.rect(5,10,level*4.6,12,RED if level == 1 else GREEN)
        a.save('ui/symbole/akku_' + str(level))
    a = Art(16,16)
    a.poly([(2,15),(16,2),(30,15),(26,17),(26,29),(6,29),(6,17)],EDGE)
    a.poly([(5,14),(16,5),(27,14),(23,15),(23,26),(9,26),(9,15)],WHITE)
    a.rect(13,18,6,9,BLUE); a.save('ui/symbole/home')
    for state in ('offen','geschlossen','unbekannt'):
        a = Art(26,20)
        a.box(2,2,28,28,2,EDGE); a.rect(5,5,22,22,INK)
        a.rect(15,5,2,22,WHITE); a.rect(5,15,22,2,WHITE)
        if state == 'offen': a.poly([(17,6),(26,9),(26,24),(17,26)],BLUE)
        if state == 'unbekannt': a.ellipse(23,23,4,4,GOLD)
        a.save('programme/thermostat/fenster_' + state)
    for state in ('normal','ausgewaehlt'):
        a = Art(16,16)
        a.ellipse(16,16,14,14,EDGE); a.ellipse(16,16,11,11,INK)
        a.line(16,16,21,9,2.5,WHITE)
        a.ellipse(16,16,4,4,GOLD if state == 'ausgewaehlt' else BLUE)
        a.save('programme/thermostat/thermostat_status_' + state)
    a = Art(16,16)
    a.box(3,2,26,28,3,BLUE); a.rect(8,4,16,9,GRAY)
    a.rect(19,5,3,7,INK); a.rect(8,18,16,10,WHITE)
    a.save('programme/paint/speichern')
    a = Art(16,16)
    a.line(7,25,24,7,7,EDGE); a.line(7,25,24,7,4,GOLD)
    a.poly([(3,29),(6,22),(10,26)],WHITE)
    a.save('programme/paint/loeschen')


def games():
    for n in range(1,7):
        a = Art(72,72)
        a.box(1,1,30,30,5,EDGE); a.box(2,2,28,27,4,WHITE)
        dots = {1:[(16,16)],2:[(9,9),(23,23)],3:[(9,9),(16,16),(23,23)],
                4:[(9,9),(23,9),(9,23),(23,23)],
                5:[(9,9),(23,9),(16,16),(9,23),(23,23)],
                6:[(x,y) for x in (9,23) for y in (8,16,24)]}[n]
        for x,y in dots: a.ellipse(x,y,2.5,2.5,INK)
        a.save('spiele/wuerfel/auge_' + str(n))
    for symbol in ('kreuz','kreis'):
        a = Art(52,52)
        if symbol == 'kreuz':
            a.line(7,7,25,25,4,RED); a.line(25,7,7,25,4,RED)
        else:
            a.ellipse(16,16,11,11,BLUE); a.ellipse(16,16,8,8,None)
        a.save('spiele/tictactoe/' + symbol)
    for name,col in [('leer',INK),('rot',RED),('gelb',GOLD)]:
        a = Art(30,30); a.ellipse(16,16,14,14,EDGE)
        a.ellipse(16,16,12.5,12.5,col)
        a.ellipse(12,10,5,2.5,GRAY if name == 'leer' else WHITE)
        a.save('spiele/viergewinnt/' + name)
    a = Art(10,10); a.rect(1,1,30,30,GREEN); a.rect(4,4,23,4,CYAN)
    a.save('spiele/snake/koerper')
    a = Art(10,10); a.ellipse(15,19,10,10,RED); a.line(15,9,20,3,3,GREEN)
    a.save('spiele/snake/futter')
    for direction in ('rechts','links','oben','unten'):
        a = Art(10,10); a.rect(1,1,30,30,GREEN)
        pts = [(24,8),(24,24)]
        for x,y in pts:
            if direction == 'links': x = 32-x
            elif direction == 'oben': x,y = y,32-x
            elif direction == 'unten': x,y = y,x
            a.ellipse(x,y,3.8,3.8,INK)
        a.save('spiele/snake/kopf_' + direction)
    for i,col in enumerate(((0,220,220),(220,220,0),(160,0,220),(0,220,0),
                            (220,0,0),(0,0,220),(220,120,0)),1):
        a = Art(11,11); a.rect(1,1,30,30,INK); a.rect(3,3,26,26,col)
        a.rect(4,4,22,4,WHITE)
        a.save('spiele/tetris/stein_' + str(i))
    for mask in range(1,16):
        for wet in (False,True):
            a = Art(34,34)
            col = CYAN if wet else (180,135,58)
            for bit,pts in [(1,(12,0,8,16)),(2,(16,12,16,8)),
                            (4,(12,16,8,16)),(8,(0,12,16,8))]:
                if mask & bit:
                    x,y,w,h = pts; a.rect(x,y,w,h,EDGE)
                    a.rect(x+1,y+1,w-2,h-2,col)
            a.box(11,11,10,10,2,EDGE); a.rect(13,13,6,6,col)
            a.save('spiele/rohr/' + ('wasser_' if wet else 'trocken_') + str(mask))
    for state,col in [('verdeckt',BLUE),('offen',GRAY),('gefunden',GREEN)]:
        a = Art(48,44); a.box(1,1,30,30,3,EDGE); a.box(2,2,28,28,3,col)
        if state == 'verdeckt':
            a.poly([(16,6),(25,16),(16,26),(7,16)],INK)
            a.poly([(16,9),(22,16),(16,23),(10,16)],CYAN)
        a.save('spiele/memory/' + state)
    a = Art(22,22); a.rect(0,0,32,1,EDGE); a.rect(0,0,1,32,EDGE)
    a.save('spiele/sudoku/gitter')
    for name,col,size in [('paddel_rot',RED,27),('paddel_blau',BLUE,27),('puck',WHITE,15)]:
        a = Art(size,size); a.ellipse(16,16,15,15,INK)
        a.ellipse(16,16,13,13,col); a.ellipse(16,16,7,7,EDGE)
        a.save('spiele/airhockey/' + name)
    for i,col in enumerate((RED,(240,136,56),GOLD,GREEN,BLUE),1):
        a = Art(28,10); a.box(1,1,30,30,3,EDGE); a.box(2,3,28,25,2,col)
        a.rect(5,5,22,3,WHITE); a.save('spiele/breakout/stein_' + str(i))
    a = Art(48,8); a.box(1,1,30,30,4,BLUE); a.rect(5,5,22,4,WHITE)
    a.save('spiele/breakout/paddel')
    a = Art(7,7); a.ellipse(16,16,14,14,WHITE); a.ellipse(12,11,5,4,CYAN)
    a.save('spiele/breakout/ball')


def menus():
    for name in ('themes','boot'):
        if name == 'boot' and (ROOT / 'icons' / (name + '.bmp')).exists():
            continue
        a = Art(40,40)
        if name == 'themes':
            for x,y,col in [(10,10,BLUE),(22,10,PURPLE),(10,22,GREEN),(22,22,GOLD)]:
                a.box(x-5,y-5,10,10,2,EDGE); a.box(x-4,y-4,8,8,2,col)
        else:
            a.box(3,4,26,22,3,EDGE); a.box(5,6,22,18,2,INK)
            a.line(16,9,16,20,2.5,CYAN); a.line(16,20,11,15,2.5,CYAN)
            a.line(16,20,21,15,2.5,CYAN); a.rect(10,28,12,2,EDGE)
        a.save('icons/' + name)
    aliases = {'dark':'hintergrund_01_dark','silber':'hintergrund_02_silber',
               'blau':'hintergrund_01_blau','neon_gruen':'hintergrund_03_neon_gruen',
               'neon_violett_cyan':'hintergrund_04_violett_cyan'}
    folder = ROOT / 'ui' / 'hintergrundbilder'
    dark = folder / 'hintergrund_01_dark.bmp'
    if not dark.exists():
        data = bytearray((folder / 'hintergrund_01_blau.bmp').read_bytes())
        off = struct.unpack_from('<I', data, 10)[0]
        w, h = struct.unpack_from('<ii', data, 18)
        stride = (w*3+3) & ~3
        for y in range(abs(h)):
            for x in range(w):
                i = off + y*stride + x*3
                b,g,r = data[i:i+3]
                lum = (77*r+150*g+29*b)//256
                data[i:i+3] = bytes((17+lum//4,13+lum//5,10+lum//6))
        dark.write_bytes(data)
    for dst,src in aliases.items():
        target = folder / (dst + '.bmp')
        if not target.exists(): shutil.copyfile(folder / (src + '.bmp'),target)


if __name__ == '__main__':
    status()
    games()
    menus()

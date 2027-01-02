"""Erzeugt 32x32-Zaunvarianten aus zaun.bmp (24-Bit-BMP, Magenta transparent)."""

from pathlib import Path
import struct
import zlib

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "sd/texturen/turino/textures"
KEY = (255, 0, 255)
N, E, S, W = 1, 2, 4, 8
NAMES = {
    N: "zaun_n", E: "zaun_e", S: "zaun_s", W: "zaun_w",
    N | S: "zaun_senkrecht",
    N | E: "zaun_ne", N | W: "zaun_nw",
    S | E: "zaun_se", S | W: "zaun_sw",
    N | E | S: "zaun_nes", E | S | W: "zaun_esw",
    N | S | W: "zaun_nsw", N | E | W: "zaun_new",
    N | E | S | W: "zaun_nesw",
}


def read_bmp(path):
    data = path.read_bytes()
    offset = struct.unpack_from("<I", data, 10)[0]
    w, h, planes, depth, compression = struct.unpack_from("<iiHHI", data, 18)
    if data[:2] != b"BM" or (w, abs(h), planes, depth, compression) != (32, 32, 1, 24, 0):
        raise ValueError("zaun.bmp muss ein unkomprimiertes 32x32-BMP mit 24 Bit sein")
    stride = (w * 3 + 3) & ~3
    result = []
    for y in range(32):
        row = offset + (y if h < 0 else 31 - y) * stride
        result.append([tuple(reversed(data[row + x * 3:row + x * 3 + 3])) for x in range(32)])
    return result


def write_bmp(path, pixels):
    body = b"".join(bytes(c for rgb in row for c in reversed(rgb)) for row in reversed(pixels))
    header = struct.pack("<2sIHHI", b"BM", 54 + len(body), 0, 0, 54)
    header += struct.pack("<IiiHHIIiiII", 40, 32, 32, 1, 24, 0, len(body), 0, 0, 0, 0)
    path.write_bytes(header + body)


def horizontal_anschliessen(source):
    p = [row[:] for row in source]
    # Die beiden Querstreben bis an die Feldgrenze verlaengern.
    for y in range(32):
        if source[y][2] != KEY:
            p[y][0] = p[y][1] = source[y][2]
        if source[y][30] != KEY:
            p[y][31] = source[y][30]
    return p


def make_fence(source, mask):
    p = [[KEY for _ in range(32)] for _ in range(32)]
    # Schmale senkrechte Streben behalten die Beleuchtung von oben links.
    rail = [(80, 52, 29), (151, 100, 51), (201, 140, 72),
            (164, 109, 54), (96, 63, 34)]
    for y in range(32):
        if (y <= 12 and mask & N) or (y >= 12 and mask & S) or mask == (N | S):
            for dx, color in enumerate(rail):
                p[y][13 + dx] = color

    def post(bottom, offset=0):
        # Eigene Pfostensilhouette ohne Reste der waagerechten Streben.
        cap = [(89, 55, 30), (179, 116, 56), (226, 161, 85),
               (209, 142, 70), (190, 123, 58), (140, 85, 39), (81, 51, 29)]
        face = [(92, 56, 30), (186, 119, 56), (169, 104, 46),
                (143, 84, 36), (93, 54, 29)]
        for dy in range(14):
            y = bottom - 13 + dy
            if not 0 <= y < 32:
                continue
            if dy == 0:
                for x in range(14, 19):
                    p[y][x + offset] = cap[x - 13]
            elif dy <= 2:
                for x in range(13, 20):
                    p[y][x + offset] = cap[x - 13]
            elif dy <= 10:
                for x in range(14, 19):
                    color = face[x - 14]
                    if x == 15 and dy in (5, 6, 9):
                        color = (202, 134, 65)
                    if x == 16 and dy in (7, 8):
                        color = (151, 92, 40)
                    p[y][x + offset] = color
            elif dy == 11:
                for x in range(14, 19):
                    p[y][x + offset] = face[x - 14] if x < 17 else (78, 48, 27)
            elif dy == 12:
                for x in range(14, 19):
                    p[y][x + offset] = (75, 48, 28)
            else:
                for x in range(15, 18):
                    p[y][x + offset] = (48, 52, 30)

    if mask == (N | S):
        post(14)
        post(30)
        return p
    if mask & (N | S) and mask & (E | W):
        # Pfosten neben den Anschluss setzen. So erreicht die senkrechte
        # Strebe sichtbar den oberen Querholm bei y=12.
        for y in range(32):
            for x in range(32):
                if (mask & E and x >= 12) or (mask & W and x <= 20):
                    color = source[y][11] if 10 <= x <= 21 else source[y][x]
                    if color != KEY:
                        p[y][x] = color
        post(21, -4 if mask & E else 4)
        for y in range(12, 22):
            if mask & S or (mask & N and y == 12):
                for dx in range(1, 5):
                    p[y][13 + dx] = rail[dx]
        return p
    # Die horizontalen Arme behalten die Pixel des Originals bis zur Kante.
    for y in range(32):
        for x in range(32):
            if (x < 13 and mask & W) or (x > 19 and mask & E):
                if source[y][x] != KEY:
                    p[y][x] = source[y][x]
    post(21)
    return p


def preview(tiles):
    # Die Vorschau zeigt verbundene Felder auf einem gruenen Hintergrund.
    layout = [[E | S, E | W | S, E | W, S | W],
              [N | S, N | E | S, E | W, N | S | W],
              [N | E, N | E | W, E | W, N | W]]
    scale, width, height = 4, 512, 384
    rows = []
    for y in range(height):
        row = bytearray([0])
        for x in range(width):
            tile = tiles[layout[y // 128][x // 128]]
            rgb = tile[(y // scale) % 32][(x // scale) % 32]
            row.extend((64, 112, 52) if rgb == KEY else rgb)
        rows.append(row)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xffffffff)

    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
    png += chunk(b"IEND", b"")
    (ROOT / "zaun_vorschau.png").write_bytes(png)


if __name__ == "__main__":
    source = horizontal_anschliessen(read_bmp(OUT / "zaun.bmp"))
    write_bmp(OUT / "zaun_waagrecht.bmp", source)
    tiles = {E | W: source}
    for mask, name in NAMES.items():
        tiles[mask] = make_fence(source, mask)
        write_bmp(OUT / (name + ".bmp"), tiles[mask])
    preview(tiles)

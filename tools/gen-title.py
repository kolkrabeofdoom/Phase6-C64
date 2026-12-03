#!/usr/bin/env python3
"""Titelbild: wandelt docs/images/titelbild-vorlage.png in ein Mehrfarben-Bitmap für den C64 um
und erzeugt src/ui/title_data.h (gepackt) sowie eine Vorschau docs/images/titelbild-c64.png.

    python3 tools/gen-title.py        (braucht Pillow und numpy)

Das Bild belegt die Zeichenzeilen 0 bis 20 (160 x 168 Punkte, vier Farben je Zelle: Schwarz als
Hintergrund und drei frei wählbare). Zeile 21 bleibt schwarz – dort schaltet das Spiel auf den
Textmodus um, die Zeilen 22 bis 24 gehören dem Text.
"""
import itertools
import os
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, '..', 'docs', 'images', 'titelbild-vorlage.png')
PREVIEW = os.path.join(HERE, '..', 'docs', 'images', 'titelbild-c64.png')
HEADER = os.path.join(HERE, '..', 'src', 'ui', 'title_data.h')

ROWS = 21                 # Zeichenzeilen mit Bild
CROP = (0.0, 0.008, 1.0, 0.895)   # Ausschnitt der Vorlage (ohne „PRESS FIRE TO START“)
BACKGROUND = 0
RECYCLED = 1702           # so viel vom gepackten Bild nutzt das Spiel später als Arbeitsspeicher

# Farben des C64 (Colodore)
PALETTE = [(0, 0, 0), (255, 255, 255), (129, 51, 56), (117, 206, 200), (142, 60, 151), (86, 172, 77),
           (46, 44, 155), (237, 241, 113), (142, 80, 41), (85, 56, 0), (196, 108, 113), (74, 74, 74),
           (123, 123, 123), (169, 255, 159), (112, 109, 235), (178, 178, 178)]


def lab(rgb):
    rgb = np.asarray(rgb, float) / 255
    rgb = np.where(rgb > 0.04045, ((rgb + 0.055) / 1.055) ** 2.4, rgb / 12.92)
    m = np.array([[0.4124, 0.3576, 0.1805], [0.2126, 0.7152, 0.0722], [0.0193, 0.1192, 0.9505]])
    xyz = rgb @ m.T / np.array([0.9505, 1, 1.089])
    f = np.where(xyz > 0.008856, np.cbrt(xyz), 7.787 * xyz + 16 / 116)
    return np.stack([116 * f[..., 1] - 16, 500 * (f[..., 0] - f[..., 1]), 200 * (f[..., 1] - f[..., 2])], -1)


def convert():
    src = Image.open(SOURCE).convert('RGB')
    w, h = src.size
    box = (int(w * CROP[0]), int(h * CROP[1]), int(w * CROP[2]), int(h * CROP[3]))
    im = src.crop(box).resize((160, ROWS * 8), Image.LANCZOS)
    dist = ((lab(np.asarray(im))[:, :, None, :] - lab(PALETTE)[None, None, :, :]) ** 2).sum(-1)

    # einzelne Ausreißer glätten: ein Punkt, dessen Farbe keiner der vier Nachbarn hat, nimmt die
    # häufigste Nachbarfarbe an (ruhigeres Bild, das sich auch besser packen lässt)
    near = dist.argmin(2)
    smooth = near.copy()
    for y in range(near.shape[0]):
        for x in range(160):
            nb = [near[yy, xx] for yy, xx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1))
                  if 0 <= yy < near.shape[0] and 0 <= xx < 160]
            if near[y, x] not in nb:
                smooth[y, x] = max(set(nb), key=nb.count)
    for y in range(near.shape[0]):
        for x in range(160):
            if smooth[y, x] != near[y, x]:
                dist[y, x, smooth[y, x]] = 0

    bitmap, screen, color = bytearray(), bytearray(), bytearray()
    out = np.zeros((ROWS * 8, 160), int)
    for cy in range(ROWS):
        for cx in range(40):
            d = dist[cy * 8:cy * 8 + 8, cx * 4:cx * 4 + 4].reshape(32, 16)
            if cy == 0 and cx == 0:
                d = np.zeros_like(d) + 1
                d[:, BACKGROUND] = 0      # Zelle oben links muss leer sein (siehe title.c)
            count = np.bincount(d.argmin(1), minlength=16)
            cand = [c for c in np.argsort(-count, kind='stable') if c != BACKGROUND][:6]
            best = None
            for combo in itertools.combinations(cand, 3):
                cols = [BACKGROUND] + list(combo)
                err = d[:, cols].min(1).sum()
                if best is None or err < best[0]:
                    best = (err, cols)
            cols = best[1]
            pick = d[:, cols].argmin(1)
            used = sorted({cols[k] for k in pick if k > 0})
            cols = [BACKGROUND] + used
            pick = d[:, cols].argmin(1).reshape(8, 4)
            for y in range(8):
                byte = 0
                for x in range(4):
                    byte = (byte << 2) | int(pick[y, x])
                    out[cy * 8 + y, cx * 4 + x] = cols[pick[y, x]]
                bitmap.append(byte)
            cols += [0] * (4 - len(cols))
            screen.append((cols[1] << 4) | cols[2])
            color.append(cols[3])
    # Zeile 21: leer (Umschaltzeile)
    bitmap += bytes(320)
    screen += bytes(40)
    color += bytes(40)

    prev = Image.new('RGB', (320, ROWS * 8))
    px = prev.load()
    for y in range(ROWS * 8):
        for x in range(160):
            px[2 * x, y] = px[2 * x + 1, y] = PALETTE[out[y, x]]
    prev.resize((640, ROWS * 16), Image.NEAREST).save(PREVIEW, optimize=True)
    return bytes(bitmap), bytes(screen), bytes(color)


def pack(data):
    """Format wie oscar_expand_lzo: Befehl < 128 = so viele Bytes wörtlich; sonst Länge (Bit 0–6)
    und ein Byte Abstand (1–255) zurück; 0 beendet. Bestmögliche Zerlegung."""
    n = len(data)
    longest = [(0, 0)] * n
    for i in range(n):
        best_len, best_off = 0, 0
        for off in range(1, min(255, i) + 1):
            length = 0
            while length < 127 and i + length < n and data[i + length - off] == data[i + length]:
                length += 1
            if length > best_len:
                best_len, best_off = length, off
        longest[i] = (best_len, best_off)
    inf = 1 << 30
    # cost[i][lit]: Bytes ab Position i; lit = 1, wenn gerade ein wörtlicher Lauf offen ist
    cost = [[inf, inf] for _ in range(n + 1)]
    step = [[None, None] for _ in range(n + 1)]
    cost[n] = [0, 0]
    for i in range(n - 1, -1, -1):
        for lit in (0, 1):
            best = (cost[i + 1][1] + 1 + (0 if lit else 1), ('lit',))
            length, off = longest[i]
            for use in range(2, length + 1):
                c = cost[i + use][0] + 2
                if c < best[0]:
                    best = (c, ('match', use, off))
            cost[i][lit], step[i][lit] = best
    out, i, lit, run = bytearray(), 0, 0, bytearray()

    def flush():
        nonlocal run
        while run:
            out.append(min(127, len(run)))
            out.extend(run[:127])
            run = run[127:]

    while i < n:
        s = step[i][lit]
        if s[0] == 'lit':
            run.append(data[i])
            i += 1
            lit = 1
        else:
            flush()
            out.extend((0x80 | s[1], s[2]))
            i += s[1]
            lit = 0
    flush()
    out.append(0)
    return bytes(out)


def unpack(packed):
    out, sp = bytearray(), 0
    while packed[sp]:
        cmd = packed[sp]
        if cmd & 0x80:
            off = packed[sp + 1]
            for _ in range(cmd & 0x7f):
                out.append(out[-off])
            sp += 2
        else:
            out.extend(packed[sp + 1:sp + 1 + cmd])
            sp += 1 + cmd
    return bytes(out)


def c_array(decl, data):
    lines = ['\t' + ', '.join(f'0x{b:02x}' for b in data[k:k + 16]) + ',' for k in range(0, len(data), 16)]
    return f'{decl}[{len(data)}] = {{\n' + '\n'.join(lines) + '\n};\n'


if __name__ == '__main__':
    bitmap, screen, color = convert()
    parts = [pack(bitmap), pack(screen), pack(color)]
    for raw, packed in zip((bitmap, screen, color), parts):
        assert unpack(packed) == raw
    blob = parts[0] + parts[1]
    assert len(blob) >= RECYCLED
    open(HEADER, 'w').write(f"""// ERZEUGT von tools/gen-title.py – nicht von Hand ändern.
// Titelbild als Mehrfarben-Bitmap, gepackt (Format wie oscar_expand_lzo).
#ifndef TITLE_DATA_H
#define TITLE_DATA_H

#include "../core/types.h"

#define TITLE_ROWS {ROWS}   // Zeichenzeilen mit Bild; die Zeile darunter ist leer

// Bitmap ({len(bitmap)} Bytes), gleich dahinter die Farbmatrix ({len(screen)} Bytes). Wird beim Start einmal
// ausgepackt; danach dient dieser Speicher dem Spiel als Arbeitsspeicher (siehe screen.h).
{c_array('u8 title_blob', blob)}
// Farbspeicher ({len(color)} Bytes) – wird bei jedem Einblenden gebraucht
{c_array('static const u8 title_color', parts[2])}
#endif
""")
    print(f'Titelbild: Bitmap {len(parts[0])}, Matrix {len(parts[1])}, Farben {len(parts[2])} Bytes gepackt')

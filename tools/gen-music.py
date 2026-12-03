#!/usr/bin/env python3
"""Die Musik der C64-Fassung: drei Stücke als Notenlisten.

    python3 tools/gen-music.py              erzeugt src/ui/music_data.h für den Abspieler im Spiel
    python3 tools/gen-music.py --sid <dir>  schreibt die Stücke zum Probehören als .sid und .prg

Komponiert ist im 50-Hz-Raster (Bilder). Die Hörproben spielen eine fertig gerechnete
Registerfolge ab; das Spiel bekommt Noten, Instrumente und Filterverlauf als Tabellen und rechnet
im 60-Hz-Interrupt selbst (Zeiten werden dafür umgerechnet).
"""
import math
import struct
import sys

PAL_CLOCK = 985248
# Ausklingzeit des SID je Release-Wert, in Bildern (50 Hz)
RELEASE_FRAMES = [math.ceil(ms / 20) for ms in (6, 24, 48, 72, 114, 168, 204, 240, 300, 750, 1500, 2400, 3000, 9000, 15000, 24000)]
NOTE_NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def note_num(name):
    """'A4' -> 57 (C0 = 0), 'F#5', 'Eb5'"""
    n = NOTE_NAMES[name[0]]
    rest = name[1:]
    if rest[0] == '#':
        n += 1
        rest = rest[1:]
    elif rest[0] == 'b':
        n -= 1
        rest = rest[1:]
    return n + 12 * int(rest)


def freq_reg(note):
    hz = 16.3516 * 2 ** (note / 12)
    return min(65535, round(hz * 16777216 / PAL_CLOCK))


def seq(text, transpose=0):
    """'A4:8 C5:4 .:4' -> [(note|None, rows)]"""
    out = []
    for tok in text.split():
        name, length = tok.split(':')
        out.append((None if name == '.' else note_num(name) + transpose, int(length)))
    return out


class Instr:
    def __init__(self, wave, ad, sr, pw=0x800, pwm=None, vib=None, arp=None, arp_step=2,
                 table=None, gate=None, release_rows=None):
        self.wave = wave          # 0x10 Dreieck, 0x20 Sägezahn, 0x40 Rechteck, 0x80 Rauschen
        self.ad = ad
        self.sr = sr
        self.pw = pw
        self.pwm = pwm            # (Bilder je Umlauf, Hub)
        self.vib = vib            # (Verzögerung in Bildern, Bilder je Umlauf, Hub in Halbtönen)
        self.arp = arp            # Halbtonschritte, reihum
        self.arp_step = arp_step  # Bilder je Schritt
        self.table = table        # Schlagzeug: [(Wellenform, Registerwert oder None)] je Bild
        self.gate = gate          # feste Tonlänge in Bildern (sonst bis kurz vor Notenende)


class Song:
    def __init__(self, title, speed, filter_fn=None, res_route=0x00, mode_vol=0x0f):
        self.title = title
        self.speed = speed        # Bilder je Zeile (Sechzehntel)
        self.voices = [[], [], []]  # je Stimme: (startzeile, note, zeilen, instrument)
        self.filter_fn = filter_fn  # Bild -> Grenzfrequenz 0..2047
        self.res_route = res_route
        self.mode_vol = mode_vol
        self.rows = 0

    def add(self, voice, start_row, events, instr):
        row = start_row
        for note, length in events:
            if note is not None:
                self.voices[voice].append((row, note, length, instr))
            row += length
        self.rows = max(self.rows, row)
        return row

    def render(self):
        """Liefert je Bild die 25 Registerwerte (None = unverändert lassen)."""
        frames_total = self.rows * self.speed
        frames = [[None] * 25 for _ in range(frames_total)]
        for v in range(3):
            base = v * 7
            events = sorted(self.voices[v], key=lambda e: e[0])
            for i, (row, note, length, ins) in enumerate(events):
                start = row * self.speed
                end = (row + length) * self.speed
                nxt = events[i + 1][0] * self.speed if i + 1 < len(events) else events[0][0] * self.speed + frames_total
                end = min(end, nxt)
                # zwei Bilder vor der nächsten Note: Hüllkurve leeren (harter Neustart)
                hard = nxt - 2
                gate_end = end - 2 if ins.gate is None else start + ins.gate
                gate_end = min(gate_end, hard)
                silent_from = gate_end + RELEASE_FRAMES[ins.sr & 15] + 2
                for f in range(start, nxt):
                    t = f - start
                    reg = frames[f % frames_total]
                    if silent_from <= f < hard:
                        continue
                    if f >= hard:
                        reg[base + 5] = 0x00
                        reg[base + 6] = 0x00
                        reg[base + 4] = ins.wave if not ins.table else 0x00
                        continue
                    wave = ins.wave
                    fr = None
                    if ins.table:
                        step = ins.table[min(t, len(ins.table) - 1)]
                        wave = step[0]
                        fr = step[1]
                    if fr is None:
                        n = note
                        if ins.arp:
                            n += ins.arp[(t // ins.arp_step) % len(ins.arp)]
                        if ins.vib and t >= ins.vib[0]:
                            n += ins.vib[2] * math.sin(2 * math.pi * (t - ins.vib[0]) / ins.vib[1])
                        fr = freq_reg(n)
                    pw = ins.pw
                    if ins.pwm:
                        pw += round(ins.pwm[1] * math.sin(2 * math.pi * f / ins.pwm[0]))
                        pw &= 0xff0
                    reg[base + 5] = ins.ad
                    reg[base + 6] = ins.sr
                    reg[base + 0] = fr & 0xff
                    reg[base + 1] = fr >> 8
                    if wave & 0x40:
                        reg[base + 2] = pw & 0xff
                        reg[base + 3] = (pw >> 8) & 0x0f
                    reg[base + 4] = wave | (1 if f < gate_end else 0)
        for f in range(frames_total):
            if self.filter_fn:
                cut = max(0, min(2047, round(self.filter_fn(f, frames_total))))
                frames[f][0x15] = 0
                frames[f][0x16] = cut >> 3
            frames[f][0x17] = self.res_route
            frames[f][0x18] = self.mode_vol
        return frames

    def stream(self):
        """Registerfolge: je Bild Paare (Register, Wert); Bit 7 am letzten Register des Bildes.
        0xE0 = Bild ohne Änderung, 0xE1 = Ende (von vorn)."""
        order = [5, 6, 0, 1, 2, 3, 4, 12, 13, 7, 8, 9, 10, 11, 19, 20, 14, 15, 16, 17, 18, 0x15, 0x16, 0x17, 0x18]
        frames = self.render()
        # Erster Durchlauf nur, um den Zustand an der Nahtstelle zu kennen; ausgegeben wird der zweite.
        state = [None] * 25
        out = bytearray()
        prefix = bytearray()
        for rnd in range(2):
            if rnd == 1:
                # Vorspann (einmalig nach dem Start): Register auf den Stand der Nahtstelle, Töne aus
                seam = [(r, (v & 0xfe) if r in (4, 11, 18) else v) for r, v in ((r, state[r]) for r in order) if v is not None]
                for k, (r, v) in enumerate(seam):
                    prefix.append(r | (0x80 if k == len(seam) - 1 else 0))
                    prefix.append(v)
                for r in (4, 11, 18):
                    if state[r] is not None:
                        state[r] &= 0xfe
            out = bytearray()
            for reg in frames:
                writes = []
                for r in order:
                    v = reg[r]
                    if v is not None and v != state[r]:
                        state[r] = v
                        writes.append((r, v))
                if not writes:
                    out.append(0xE0)
                    continue
                for k, (r, v) in enumerate(writes):
                    out.append(r | (0x80 if k == len(writes) - 1 else 0))
                    out.append(v)
        return bytes(prefix), bytes(out), frames


def player(base, data_addr, loop_addr):
    """6502-Abspieler. Einsprung: base = init, base+3 = play."""
    code = bytearray()
    labels = {}
    fix = []

    def emit(*b):
        code.extend(b)

    def branch(op, label):
        emit(op, 0)
        fix.append((len(code) - 1, label))

    lo, hi = data_addr & 0xff, data_addr >> 8
    emit(0x4c, 0, 0)            # jmp init
    fix_init = 1
    emit(0x4c, 0, 0)            # jmp play
    fix_play = 4
    labels['init'] = len(code)
    emit(0xa9, lo, 0x85, 0xfb)  # lda #<data : sta $fb
    emit(0xa9, hi, 0x85, 0xfc)
    emit(0xa2, 0x18, 0xa9, 0x00)
    labels['clr'] = len(code)
    emit(0x9d, 0x00, 0xd4)      # sta $d400,x
    emit(0xca)                  # dex
    branch(0x10, 'clr')         # bpl
    emit(0x60)
    labels['play'] = len(code)
    emit(0xa0, 0x00)            # ldy #0
    labels['loop'] = len(code)
    emit(0xb1, 0xfb)            # lda ($fb),y
    emit(0xc9, 0xe1)
    branch(0xf0, 'restart')
    emit(0xc9, 0xe0)
    branch(0xf0, 'empty')
    emit(0x48)                  # pha
    emit(0x29, 0x1f, 0xaa)      # and #$1f : tax
    emit(0xc8)                  # iny
    emit(0xb1, 0xfb)
    emit(0x9d, 0x00, 0xd4)
    emit(0xc8)
    emit(0x68)                  # pla
    branch(0x10, 'loop')        # bpl: weitere Register in diesem Bild
    labels['done'] = len(code)
    emit(0x98, 0x18, 0x65, 0xfb, 0x85, 0xfb)  # tya : clc : adc $fb : sta $fb
    branch(0x90, 'ret')
    emit(0xe6, 0xfc)
    labels['ret'] = len(code)
    emit(0x60)
    labels['empty'] = len(code)
    emit(0xc8)
    branch(0xd0, 'done')
    labels['restart'] = len(code)
    emit(0xa9, loop_addr & 0xff, 0x85, 0xfb, 0xa9, loop_addr >> 8, 0x85, 0xfc)
    emit(0xa0, 0x00)
    branch(0xf0, 'loop')
    for pos, label in fix:
        off = labels[label] - (pos + 1)
        assert -128 <= off <= 127
        code[pos] = off & 0xff
    for pos, label in ((fix_init, 'init'), (fix_play, 'play')):
        addr = base + labels[label]
        code[pos] = addr & 0xff
        code[pos + 1] = addr >> 8
    return bytes(code)


def build(song, author='Frank Kroener / Claude', released='2026 Phase Six: NEXUS'):
    prefix, data, frames = song.stream()
    base = 0x1000
    probe = player(base, 0, 0)
    data_addr = base + len(probe)
    code = player(base, data_addr, data_addr + len(prefix))
    body = code + prefix + data + bytes([0xE1])
    assert base + len(body) < 0xd000, f'{song.title}: zu groß ({len(body)} Bytes)'

    def field(text):
        return text.encode('latin-1')[:31].ljust(32, b'\0')

    header = b'PSID' + struct.pack('>HHHHHHHI', 2, 0x7c, 0, base, base + 3, 1, 1, 0)
    header += field(song.title) + field(author) + field(released)
    # Flags: PAL (Bit 2), SID-Modell 6581 und 8580 (Bits 4 und 5)
    header += struct.pack('>HBBBB', 0x0004 | 0x0030, 0, 0, 0, 0)
    sid = header + struct.pack('<H', base) + body

    # Zum Starten als Programm: BASIC-Zeile, Warteschleife auf die Rasterzeile, Abspieler bei $1000
    stub = bytes([0x0b, 0x08, 0x0a, 0x00, 0x9e]) + b'2061' + bytes([0, 0, 0])
    boot = bytes([
        0x78,                    # sei
        0x20, 0x00, 0x10,        # jsr init
        0xa9, 0xfa, 0xcd, 0x12, 0xd0, 0xd0, 0xfb,   # lda #$fa : cmp $d012 : bne
        0x20, 0x03, 0x10,        # jsr play
        0xa9, 0xfa, 0xcd, 0x12, 0xd0, 0xf0, 0xfb,   # warten, bis die Zeile vorbei ist
        0x4c, 0x11, 0x08,        # jmp zur ersten Warteschleife
    ])
    head = stub + boot
    pad = bytes(base - 0x0801 - len(head))
    prg = struct.pack('<H', 0x0801) + head + pad + body
    return sid, prg, len(body), len(frames)


# ------------------------------------------------------------------------------------------
# Stück A: "Sequenz" – Berliner Schule: laufende Sequenz, Echo, langsames Thema
# ------------------------------------------------------------------------------------------
def song_sequenz():
    def cutoff(f, total):
        cycle = total / 4
        # je Durchgang einmal öffnen und wieder schließen, insgesamt langsam heller
        phase = (f % cycle) / cycle
        return 260 + 420 * (0.5 - 0.5 * math.cos(2 * math.pi * phase)) + 180 * math.sin(math.pi * f / total)

    s = Song('NEXUS - Sequenz', speed=6, filter_fn=cutoff, res_route=0xa1, mode_vol=0x1f)
    seq_i = Instr(0x40, 0x06, 0x64, pw=0x600, pwm=(160, 0x300), gate=4)
    echo_i = Instr(0x40, 0x08, 0x25, pw=0x280, pwm=(210, 0x100), gate=3)
    lead_i = Instr(0x40, 0x48, 0x8a, pw=0x800, pwm=(120, 0x380), vib=(18, 10, 0.18))
    lead2_i = Instr(0x20, 0x38, 0x7a, vib=(14, 9, 0.2))

    chords = [('A1', 3), ('A1', 3), ('F1', 4), ('F1', 4), ('G1', 4), ('G1', 4), ('E1', 3), ('E1', 3)]
    plain = [0, 12, 7, 12, 0, 7, 12, 19]

    def steps(root, third, variant):
        if variant:
            return [0, 12, 12 + third, 12, 7, 12, 12 + third, 19]
        return plain

    for cyc in range(4):
        for bar, (root, third) in enumerate(chords):
            row = (cyc * 8 + bar) * 16
            pat = steps(root, third, cyc == 2)
            r = note_num(root)
            s.add(0, row, [(r + pat[i % 8], 1) for i in range(16)], seq_i)
            # Echo: punktierte Achtel später, eine Oktave höher (ab dem fünften Takt)
            if cyc > 0 or bar >= 4:
                s.add(2, row + 3, [(r + 12 + pat[i % 8], 1) for i in range(16)], echo_i)

    theme1 = ('A4:8 C5:4 E5:4  E5:10 D5:2 C5:4  A4:8 C5:4 F5:4  F5:6 E5:2 C5:8 '
              'D5:8 B4:4 G4:4  G5:6 F5:2 D5:8  E5:8 G5:4 E5:4  B4:12 .:4')
    theme2 = ('A5:4 G5:2 E5:2 C5:4 E5:4  A5:6 G5:2 E5:8  A5:4 F5:2 C5:2 A4:4 C5:4  F5:6 G5:2 A5:8 '
              'B5:4 G5:2 D5:2 B4:4 D5:4  G5:6 A5:2 B5:8  G5:4 E5:2 B4:2 G4:4 B4:4  E5:12 .:4')
    s.add(1, 8 * 16, seq(theme1), lead_i)
    s.add(1, 16 * 16, seq(theme2), lead2_i)
    s.add(1, 24 * 16, seq(theme1), lead_i)
    s.rows = 32 * 16
    return s


# ------------------------------------------------------------------------------------------
# Stück B: "Tiefe" – langsam und dunkel: Bordun, einsame Melodie mit Echo, flirrende Akkorde
# ------------------------------------------------------------------------------------------
def song_tiefe():
    def cutoff(f, total):
        return 200 + 150 * math.sin(2 * math.pi * f / 512) + 90 * math.sin(2 * math.pi * f / 1400)

    s = Song('NEXUS - Tiefe', speed=8, filter_fn=cutoff, res_route=0x71, mode_vol=0x1f)
    drone_i = Instr(0x20, 0xa9, 0xcb)
    mel_i = Instr(0x10, 0x5a, 0xab, vib=(24, 11, 0.16))
    echo_i = Instr(0x10, 0x6a, 0x4a, vib=(24, 11, 0.16))
    pad_i = Instr(0x40, 0x9a, 0x6b, pw=0x380, pwm=(300, 0x280), arp=[0, 7, 12, 7], arp_step=3)

    drone = 'D2:32 D2:32 Bb1:32 G1:32 D2:32 D2:32 Eb2:32 A1:32'
    s.add(0, 0, seq(drone), drone_i)

    mel = ('.:4 A4:6 D5:6  F5:10 E5:6  D5:12 .:4  .:8 A4:4 C5:4 '
           'D5:10 C5:6  Bb4:12 .:4  .:4 G4:6 Bb4:6  D5:10 C5:6 '
           'A4:12 .:4  .:4 D5:4 F5:4 A5:4  A5:10 G5:6  F5:8 E5:4 D5:4 '
           'Eb5:10 G5:6  Bb5:12 .:4  A5:8 G5:4 E5:4  C#5:12 .:4')
    s.add(1, 0, seq(mel), mel_i)
    # erste Hälfte: Echo der Melodie, drei Zeilen später
    first_half = ('.:4 A4:6 D5:6  F5:10 E5:6  D5:12 .:4  .:8 A4:4 C5:4 '
                  'D5:10 C5:6  Bb4:12 .:4  .:4 G4:6 Bb4:6  D5:10 C5:3')
    s.add(2, 3, seq(first_half), echo_i)
    # zweite Hälfte: Akkorde als langsames Flirren (Grundton, Quinte, Oktave)
    pads = 'D4:32 D4:32 Eb4:32 A3:32'
    s.add(2, 8 * 16, seq(pads), pad_i)
    s.rows = 16 * 16
    return s


# ------------------------------------------------------------------------------------------
# Stück C: "Vorstoß" – treibend: Oktavbass, Schlagzeug, eingängiges Thema
# ------------------------------------------------------------------------------------------
def song_vorstoss():
    def cutoff(f, total):
        return 520 + 160 * math.sin(2 * math.pi * f / 768)

    s = Song('NEXUS - Vorstoss', speed=6, filter_fn=cutoff, res_route=0x41, mode_vol=0x1f)
    bass_i = Instr(0x40, 0x05, 0x86, pw=0x500, pwm=(180, 0x200), gate=8)
    lead_i = Instr(0x40, 0x16, 0x99, pw=0x800, pwm=(96, 0x300), vib=(12, 8, 0.2))
    lead_b = Instr(0x20, 0x16, 0xc9, vib=(12, 8, 0.2))
    kick = Instr(0x10, 0x04, 0x05, gate=5,
                 table=[(0x80, 0x3000), (0x40, 0x0a00), (0x10, 0x0700), (0x10, 0x0500), (0x10, 0x0380), (0x10, 0x0280)])
    snare = Instr(0x80, 0x06, 0x06, gate=4,
                  table=[(0x80, 0x5800), (0x40, 0x1400), (0x80, 0x4800), (0x80, 0x4000), (0x80, 0x3800)])
    hat = Instr(0x80, 0x02, 0x02, gate=1, table=[(0x80, 0xc000), (0x80, 0xe000)])

    def bass(root):
        r = note_num(root)
        return [(r + o, 2) for o in (0, 12, 0, 12, 0, 12, 7, 12)]

    part_a = ['E2', 'E2', 'C2', 'D2', 'E2', 'E2', 'C2', 'B1']
    part_b = ['G1', 'D2', 'A1', 'E2', 'G1', 'D2', 'C2', 'B1']
    order = part_a + part_a + part_b + part_a
    for bar, root in enumerate(order):
        row = bar * 16
        s.add(0, row, bass(root), bass_i)
        fill = bar % 8 == 7
        for step in range(16):
            if step in (0, 8) or (fill and step == 10):
                s.add(2, row + step, [(0, 1)], kick)
            elif step in (4, 12) or (fill and step in (14, 15)):
                s.add(2, row + step, [(0, 1)], snare)
            elif step % 2 == 0 or (bar >= 8 and step % 4 == 3):
                s.add(2, row + step, [(0, 1)], hat)

    a1 = ('E5:3 G5:3 B5:2 A5:4 G5:4  F#5:3 G5:3 E5:10  E5:3 G5:3 C6:2 B5:4 G5:4  A5:3 F#5:3 D5:10 '
          'E5:3 G5:3 B5:2 A5:4 G5:4  B5:3 A5:3 G5:2 F#5:4 E5:4  G5:4 E5:4 C5:4 E5:4  F#5:6 D#5:2 B4:8')
    a2 = ('E5:3 G5:3 B5:2 A5:4 G5:4  F#5:3 G5:3 E5:10  E5:3 G5:3 C6:2 B5:4 G5:4  A5:3 F#5:3 D5:10 '
          'E5:3 G5:3 B5:2 A5:4 G5:4  B5:3 A5:3 G5:2 F#5:4 E5:4  G5:4 E5:4 C5:4 E5:4  B5:8 F#5:4 D#5:4')
    b1 = ('D5:4 G5:4 B5:6 A5:2  A5:4 F#5:4 D5:8  C5:4 E5:4 A5:6 G5:2  G5:4 E5:4 B4:8 '
          'D5:4 G5:4 B5:6 D6:2  D6:4 A5:4 F#5:8  E5:2 G5:2 C6:4 B5:4 G5:4  F#5:4 A5:4 B5:8')
    s.add(1, 0, seq(a1), lead_i)
    s.add(1, 8 * 16, seq(a2), lead_i)
    s.add(1, 16 * 16, seq(b1), lead_b)
    s.add(1, 24 * 16, seq(a2), lead_i)
    s.rows = 32 * 16
    return s


# ------------------------------------------------------------------------------------------
# Tabellen für den Abspieler im Spiel
# ------------------------------------------------------------------------------------------
TICKS = 60 / 50          # Interrupt-Takte je Bild
EV_REST, EV_END = 0x7f, 0xff
NONE = 255


def flat_events(song, v, instruments):
    """Eine Stimme als lückenlose Folge (Note oder Pause, Instrument, Zeilen)."""
    total = song.rows
    events = sorted(((row % total, note, length, ins) for row, note, length, ins in song.voices[v]), key=lambda e: e[0])
    out = []

    def rest(rows):
        while rows > 0:
            n = min(32, rows)
            out.append((EV_REST, 0, n))
            rows -= n

    pos = 0
    for i, (row, note, length, ins) in enumerate(events):
        assert row >= pos, f'{song.title}: Überschneidung in Stimme {v + 1}, Zeile {row}'
        rest(row - pos)
        nxt = events[i + 1][0] if i + 1 < len(events) else total
        length = min(length, nxt - row)
        assert 1 <= length <= 32 and 0 <= note < 96
        if ins not in instruments:
            instruments.append(ins)
        out.append((note, instruments.index(ins), length))
        pos = row + length
    rest(total - pos)
    assert sum(e[2] for e in out) == total
    return out


def export_header(songs, path):
    ins_all, data, starts, filt, filt_first, ins_first = [], bytearray(), [], [], [], []
    drum_wave, drum_freq = [], []
    for song in songs:
        instruments = []
        voices = [flat_events(song, v, instruments) for v in range(3)]
        assert len(instruments) <= 8
        ins_first.append(len(ins_all))
        ins_all.extend(instruments)
        for ev in voices:
            starts.append(len(data))
            for note, ins, rows in ev:
                data += bytes([note, (ins << 5) | (rows - 1)])
            data.append(EV_END)
        filt_first.append(len(filt))
        total_frames = song.rows * song.speed
        assert song.rows % 4 == 0
        for row in range(0, song.rows, 4):
            cut = max(0, min(2047, round(song.filter_fn(row * song.speed, total_frames))))
            filt.append(cut >> 3)

    def ins_row(i):
        if i.vib:
            assert 0.15 <= i.vib[2] <= 0.22, 'der Abspieler kennt nur eine Vibratotiefe'
        if i.arp:
            assert i.arp == [0, 7, 12, 7], 'der Abspieler kennt nur dieses Arpeggio'
        drum = NONE
        if i.table:
            drum = len(drum_wave)
            for wave, freq in i.table:
                drum_wave.append(wave)
                drum_freq.append(freq >> 8)
        depth = i.pwm[1] if i.pwm else 0
        return {
            'wave': i.wave, 'ad': i.ad, 'sr': i.sr,
            'gate': round(i.gate * TICKS) if i.gate else 0,
            'pw': i.pw >> 4, 'pw_lo': (i.pw - depth) >> 4, 'pw_hi': (i.pw + depth) >> 4,
            'pw_speed': max(1, round(4 * depth / (i.pwm[0] * TICKS))) if i.pwm else 0,
            'vib': round(i.vib[0] * TICKS) if i.vib else NONE,
            'arp': 1 if i.arp else 0,
            'drum': drum, 'drum_len': len(i.table) if i.table else 0,
        }

    rows = [ins_row(i) for i in ins_all]

    def arr(ctype, name, values, fmt='{}', per_row=16, comment=''):
        lines = []
        for k in range(0, len(values), per_row):
            lines.append('\t' + ', '.join(fmt.format(x) for x in values[k:k + per_row]) + ',')
        note = f' // {comment}' if comment else ''
        return f'static const {ctype} {name}[{len(values)}] = {{{note}\n' + '\n'.join(lines) + '\n};\n'

    def col(key):
        return [r[key] for r in rows]

    hx = '0x{:02x}'
    tempo = [max(1024, round((125 - level * 5) / 1000 * 60 * 256)) for level in range(25)]
    song_tempo = [round(s.speed * TICKS * 256) for s in songs]
    h = f"""// ERZEUGT von tools/gen-music.py – nicht von Hand ändern.
// Die drei Musikstücke der C64-Fassung als Tabellen für den Abspieler in sound.c.
#ifndef MUSIC_DATA_H
#define MUSIC_DATA_H

#include "../core/types.h"

#define MUSIC_SONGS {len(songs)}
#define EV_REST 0x{EV_REST:02x}
#define EV_END 0x{EV_END:02x}

// Tonhöhen C0 … C8 als SID-Registerwerte (PAL)
{arr('u16', 'music_freq', [freq_reg(n) for n in range(97)], '0x{:04x}', 12)}
// Noten: je Ereignis zwei Bytes – Note (EV_REST = Pause), dann Instrument (3 Bit) und Zeilen-1 (5 Bit).
// Jede Stimme endet mit EV_END und beginnt dann von vorn.
{arr('u8', 'music_data', list(data), hx, 16)}
// Anfang der drei Stimmen je Stück
{arr('u16', 'song_voice', starts, '{}', 3)}
// Filterverlauf (Register $D416), ein Wert je vier Zeilen
{arr('u8', 'music_filter', filt, '{}', 16)}
{arr('u16', 'song_filter', filt_first)}
{arr('u16', 'song_rows', [s.rows for s in songs])}
{arr('u8', 'song_resfilt', [s.res_route for s in songs], hx, comment='Resonanz und gefilterte Stimmen')}
{arr('u8', 'song_ins', ins_first, comment='erstes Instrument des Stücks')}
{arr('u16', 'song_tempo', song_tempo, comment='Zeilenlänge in 1/256 Takten')}
// Zeilenlänge des Spielstücks je Ebene: (125 - Ebene * 5) ms, mindestens 4 Takte
#define MAX_TEMPO_LEVEL {len(tempo) - 1}
{arr('u16', 'music_tempo', tempo, '{}', 8)}
// Instrumente (nach Feldern getrennt, damit der Interrupt ohne Multiplikation auskommt)
#define MUSIC_INSTRUMENTS {len(rows)}
{arr('u8', 'ins_wave', col('wave'), hx)}
{arr('u8', 'ins_ad', col('ad'), hx)}
{arr('u8', 'ins_sr', col('sr'), hx)}
{arr('u8', 'ins_gate', col('gate'), comment='feste Tonlänge in Takten, 0 = bis zum Notenende')}
{arr('u8', 'ins_pw', col('pw'), hx, comment='Pulsbreite / 16')}
{arr('u8', 'ins_pw_lo', col('pw_lo'), hx)}
{arr('u8', 'ins_pw_hi', col('pw_hi'), hx)}
{arr('u8', 'ins_pw_speed', col('pw_speed'), comment='Pulsbreitenänderung je Takt, 0 = fest')}
{arr('u8', 'ins_vib', col('vib'), comment='Vibrato ab Takt …, 255 = keins')}
{arr('u8', 'ins_arp', col('arp'), comment='1 = Akkord flirrt (Grundton, Quinte, Oktave)')}
{arr('u8', 'ins_drum', col('drum'), comment='Schlagzeug: erster Eintrag der Klangtabelle, 255 = keins')}
{arr('u8', 'ins_drum_len', col('drum_len'))}
// Schlagzeug: Wellenform und Tonhöhe (oberes Byte) je Takt
{arr('u8', 'drum_wave', drum_wave, hx)}
{arr('u8', 'drum_freq', drum_freq, hx)}
#endif
"""
    open(path, 'w').write(h)
    print(f'Musik: {len(data)} Bytes Noten, {len(filt)} Bytes Filter, {len(rows)} Instrumente')


# Reihenfolge wie MUSIC_* in sound.h
SONGS = (('tiefe', song_tiefe), ('sequenz', song_sequenz), ('vorstoss', song_vorstoss))

if __name__ == '__main__':
    import os
    if len(sys.argv) > 2 and sys.argv[1] == '--sid':
        out = sys.argv[2]
        for name, make in SONGS:
            sid, prg, size, frames = build(make())
            open(f'{out}/nexus-{name}.sid', 'wb').write(sid)
            open(f'{out}/nexus-{name}.prg', 'wb').write(prg)
            print(f'{name}: {size} Bytes, {frames} Bilder = {frames / 50:.1f} s')
    else:
        here = os.path.dirname(os.path.abspath(__file__))
        export_header([make() for _, make in SONGS], os.path.join(here, '..', 'src', 'ui', 'music_data.h'))

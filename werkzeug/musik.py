# Merles Winterflitzer – eigener Chiptune + Geraeusche.
# daten/MUSIK.RAW  (8 Bit signed, mono, 22222 Hz, Endlosschleife)
# src/gen_sfx.h    (Geraeusche als signed 8 Bit)
# shots/musik.wav  (zum Anhoeren)
import os, wave
import numpy as np

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)
RATE = 22222
BPM = 140
ACHTEL = 60.0 / BPM / 2

NOTEN = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'H': 11, 'B': 10}

def freq(n):
    """'C5', 'F#4', 'B4' (=Bb) -> Hz"""
    name, rest = n[0], n[1:]
    halb = NOTEN[name]
    if rest.startswith('#'):
        halb += 1; rest = rest[1:]
    okt = int(rest)
    m = 12 * (okt + 1) + halb
    return 440.0 * 2 ** ((m - 69) / 12)

def rechteck(f, n, duty=0.25, t0=0):
    t = (np.arange(n) + t0) * f / RATE
    return np.where((t % 1.0) < duty, 1.0, -1.0)

def dreieck(f, n):
    t = np.arange(n) * f / RATE
    return 4 * np.abs((t % 1.0) - 0.5) - 1

def huelle(n, a=0.005, d=0.6, s=0.55, r=0.03):
    t = np.arange(n) / RATE
    e = np.minimum(1, t / a) * (s + (1 - s) * np.exp(-t / max(d * n / RATE, 1e-3) * 3))
    rn = int(r * RATE)
    if rn < n:
        e[-rn:] *= np.linspace(1, 0, rn)
    return e

def spur(zeilen):
    """Zeilen mit je 8 Achteln: 'C5 . E5 - G5 ...'  '.' = Pause, '-' = halten"""
    ev = []
    for z in zeilen:
        teile = z.split()
        assert len(teile) == 8, z
        ev.extend(teile)
    return ev

def rendern(ev, stimme, laut):
    n_ach = int(ACHTEL * RATE)
    out = np.zeros(len(ev) * n_ach)
    i = 0
    while i < len(ev):
        e = ev[i]
        if e in ('.', '-'):
            i += 1; continue
        lang = 1
        while i + lang < len(ev) and ev[i + lang] == '-':
            lang += 1
        n = lang * n_ach - int(0.012 * RATE)
        f = freq(e)
        if stimme == 'lead':
            vib = 1 + 0.004 * np.sin(np.arange(n) / RATE * 2 * np.pi * 6) * np.minimum(1, np.arange(n) / (0.15 * RATE))
            ph = np.cumsum(f * vib / RATE)
            w = np.where((ph % 1.0) < 0.25, 1.0, -1.0) * huelle(n, d=0.5, s=0.6)
        elif stimme == 'echo':
            w = rechteck(f, n, 0.125) * huelle(n, d=0.2, s=0.3)
        elif stimme == 'bass':
            w = dreieck(f, n) * huelle(n, d=0.8, s=0.8)
        elif stimme == 'arp':
            w = rechteck(f, n, 0.5) * huelle(n, d=0.15, s=0.15)
        out[i * n_ach:i * n_ach + n] += w * laut
        i += lang
    return out

# ---------- Komposition (eigene Melodie) ----------
A = [
    "C5 . E5 . G5 E5 A5 -",
    "G5 . F5 E5 D5 . E5 .",
    "C5 . E5 . G5 E5 C6 -",
    "H5 - G5 . . . G4 .",
    "A5 . A5 G5 F5 . F5 E5",
    "D5 . D5 E5 F5 . A5 .",
    "G5 E5 C6 - H5 G5 D5 .",
    "C5 - - . . . G4 .",
]
B = [
    "A5 . C6 . E6 - C6 .",
    "F5 . A5 . C6 - A5 .",
    "G5 . E5 . G5 C6 E6 .",
    "D6 - H5 . G5 . . .",
    "A5 C6 A5 E5 A5 . H5 .",
    "C6 . A5 . F5 . A5 .",
    "G5 H5 D6 H5 G5 . F5 .",
    "E5 - D5 - C5 . . .",
]
AKK_A = ['C', 'F G', 'C', 'G', 'F', 'D', 'G', 'C']
AKK_B = ['A', 'F', 'C', 'G', 'A', 'F', 'G', 'C']
GRUND = {'C': ('C3', 'G3', ['C5', 'E5', 'G5']), 'F': ('F2', 'C3', ['F4', 'A4', 'C5']),
         'G': ('G2', 'D3', ['G4', 'H4', 'D5']), 'A': ('A2', 'E3', ['A4', 'C5', 'E5']),
         'D': ('D3', 'A3', ['D5', 'F5', 'A5'])}

def bass_takt(akk):
    teile = akk.split()
    z = []
    for k in range(8):
        a = teile[0] if len(teile) == 1 or k < 4 else teile[1]
        r, q, _ = GRUND[a]
        z.append([r, r, q, r, r, q, r, q][k] if k % 2 == 0 else ([r, q][k // 2 % 2].replace('2', '3').replace('3', '3') if False else '.'))
    # Bass: Grundton auf 1, Quinte auf 3, Achtel dazwischen leicht
    z = []
    for k in range(8):
        a = teile[0] if len(teile) == 1 or k < 4 else teile[1]
        r, q, _ = GRUND[a]
        z.append({0: r, 1: '.', 2: r, 3: q, 4: r, 5: '.', 6: q, 7: r}[k])
    return " ".join(z)

def arp_takt(akk):
    teile = akk.split()
    z = []
    for k in range(8):
        a = teile[0] if len(teile) == 1 or k < 4 else teile[1]
        _, _, ak = GRUND[a]
        z.append(ak[[0, 1, 2, 1][k % 4]])
    return " ".join(z)

lead = A + B + A + B
bass = [bass_takt(a) for a in AKK_A + AKK_B] * 2
arp = ["." * 1 + " ." * 7] * 16 + [arp_takt(a) for a in AKK_A + AKK_B]

mel = rendern(spur(lead), 'lead', 0.26)
# Echo: Melodie eine Achtel spaeter, leise
ev = spur(lead)
mel += rendern(['.'] + ev[:-1], 'echo', 0.07)
mel += rendern(spur(bass), 'bass', 0.30)
mel += rendern(spur(arp), 'arp', 0.07)

# Schlagzeug
n_ach = int(ACHTEL * RATE)
ges = len(mel)
rng = np.random.default_rng(7)
def kick():
    n = int(0.09 * RATE); t = np.arange(n) / RATE
    f = 120 * np.exp(-t * 30) + 45
    return np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 28)
def hat():
    n = int(0.03 * RATE)
    return rng.uniform(-1, 1, n) * np.exp(-np.arange(n) / RATE * 140)
def snare():
    n = int(0.12 * RATE); t = np.arange(n) / RATE
    return (rng.uniform(-1, 1, n) * 0.8 + 0.4 * np.sin(2 * np.pi * 190 * t)) * np.exp(-t * 30)
dr = np.zeros(ges)
for k in range(ges // n_ach):
    p = k * n_ach
    pos = k % 8
    def add(x, l):
        e = min(ges, p + len(x)); dr[p:e] += x[:e - p] * l
    if pos in (0, 4): add(kick(), 0.30)
    if pos in (2, 6): add(snare(), 0.13)
    if pos % 2 == 1: add(hat(), 0.06)
mix = mel + dr
mix = np.tanh(mix * 1.1) * 0.9
musik = np.clip(mix * 127, -127, 127).astype(np.int8)
os.makedirs(os.path.join(WURZEL, 'daten'), exist_ok=True)
musik.tofile(os.path.join(WURZEL, 'daten', 'MUSIK.RAW'))

# ---------- Geraeusche ----------
def sweep(f0, f1, dauer, duty=0.5, ab=6):
    n = int(dauer * RATE); t = np.arange(n) / RATE
    f = f0 * (f1 / f0) ** (t / dauer)
    ph = np.cumsum(f / RATE)
    return np.where(ph % 1 < duty, 1.0, -1.0) * np.exp(-t * ab)

def tonfolge(noten, dauer, duty=0.25):
    teile = []
    for nt in noten:
        n = int(dauer * RATE)
        teile.append(rechteck(freq(nt), n, duty) * huelle(n, d=0.4, s=0.3))
    return np.concatenate(teile)

def glocke(nt, dauer=0.7):
    """Glockenspiel-Platte: unharmonische Teiltoene wie bei einer echten Metallplatte, weicher Anschlag"""
    n = int(dauer * RATE); t = np.arange(n) / RATE; f = freq(nt)
    x = np.zeros(n)
    for verh, laut, abkl in ((1.0, 1.0, 4.0), (2.76, 0.32, 9.0), (5.40, 0.12, 18.0), (8.93, 0.05, 30.0)):
        if f * verh < RATE / 2.2:
            x += laut * np.sin(2 * np.pi * f * verh * t) * np.exp(-t * abkl)
    x += 0.15 * np.sin(2 * np.pi * f * 4 * t) * np.exp(-t * 60)      # heller "Ting" beim Anschlag
    return x * np.minimum(1, t * 1500) * 0.42

def schellen(saat, dauer=0.32):
    """Schlittenglocken: viele kleine Schellen mit hohen, unharmonischen Toenen, leicht versetzt geschuettelt"""
    r = np.random.default_rng(saat)
    n = int(dauer * RATE); t = np.arange(n) / RATE
    x = np.zeros(n)
    for k in range(9):
        t0 = r.uniform(0, 0.07); f = r.uniform(2300, 4300)
        tt = np.clip(t - t0, 0, None); an = (t >= t0)
        for verh, laut in ((1.0, 1.0), (1.47, 0.5), (2.09, 0.25)):
            if f * verh < RATE / 2.2:
                x += an * laut * np.sin(2 * np.pi * f * verh * tt + r.uniform(0, 6)) * np.exp(-tt * r.uniform(14, 22))
    rausch = r.uniform(-1, 1, n)
    rausch = rausch - np.concatenate(([0], rausch[:-1]))                 # nur hohes Rasseln
    x += rausch * 0.35 * np.exp(-t * 30)
    return x / np.abs(x).max() * 0.5 * np.minimum(1, t * 3000)

sfx = {
    'GLOCKE1': glocke('C5'), 'GLOCKE2': glocke('E5'), 'GLOCKE3': glocke('G5'), 'GLOCKE4': glocke('C6'),
    'SPRUNG': sweep(300, 900, 0.16, 0.5, 8) * 0.45,
    'STERN': tonfolge(['E6', 'H6'], 0.05, 0.5) * 0.4,
    'HERZ': tonfolge(['C6', 'E6', 'G6', 'C7'], 0.05, 0.5) * 0.4,
    'AUTSCH': (sweep(500, 120, 0.3, 0.5, 6) * 0.5 + rng.uniform(-1, 1, int(0.3 * RATE)) * np.exp(-np.arange(int(0.3 * RATE)) / RATE * 12) * 0.25),
    'KLICK': tonfolge(['G5'], 0.035, 0.5) * 0.35,
    'OK': tonfolge(['C6', 'G6'], 0.05, 0.5) * 0.4,
    'TRUHE': tonfolge(['C5', 'E5', 'G5', 'C6', 'E6', 'G6', 'C7'], 0.06, 0.25) * 0.45,
    'ZIEL': tonfolge(['G5', 'G5', 'C6', '.', 'E6', 'D6', 'E6'][:3] + ['E6', 'D6', 'G6'], 0.11, 0.25) * 0.45,
    'SCHADE': tonfolge(['G5', 'E5', 'C5', 'G4'], 0.14, 0.5) * 0.35,
    'BREMS': (rng.uniform(-1, 1, int(0.2 * RATE)) * np.exp(-np.arange(int(0.2 * RATE)) / RATE * 10)) * 0.15,
    'SCHELLEN1': schellen(3), 'SCHELLEN2': schellen(11),
}
for nm in ('GLOCKE1', 'GLOCKE3', 'SCHELLEN1'):     # zum Anhoeren
    with wave.open(os.path.join(WURZEL, 'shots', nm.lower() + '.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
        w.writeframes((np.clip(np.tile(sfx[nm], 1) * 127, -127, 127).astype(np.int16) + 128).astype(np.uint8).tobytes())
with open(os.path.join(WURZEL, 'src', 'gen_sfx.h'), 'w', newline='\n') as f:
    f.write("/* erzeugt von werkzeug/musik.py */\n")
    namen = list(sfx)
    f.write("enum { " + ", ".join("T_" + n for n in namen) + ", T_ANZAHL };\n")
    for n, x in sfx.items():
        d = np.clip(x * 127, -127, 127).astype(np.int8)
        f.write(f"static const signed char sfx_{n.lower()}[{len(d)}] = {{" + ",".join(map(str, d)) + "};\n")
    f.write("static const signed char *const sfx_daten[] = {" + ",".join("sfx_" + n.lower() for n in namen) + "};\n")
    f.write("static const int sfx_laenge[] = {" + ",".join(f"sizeof sfx_{n.lower()}" for n in namen) + "};\n")

with wave.open(os.path.join(WURZEL, 'shots', 'musik.wav'), 'wb') as w:
    w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
    w.writeframes((musik.astype(np.int16) + 128).astype(np.uint8).tobytes())
print("Musik", round(len(musik) / RATE, 1), "s,", len(musik), "Bytes; Spitze", int(np.abs(musik).max()))

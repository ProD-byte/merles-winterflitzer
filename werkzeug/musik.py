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

def aufnahme(name, von, bis, laut=0.6):
    """Stueck aus einer echten Aufnahme (daten/sfx/*.wav, 16 Bit mono) auf 22222 Hz bringen"""
    from scipy.io import wavfile
    r, x = wavfile.read(os.path.join(WURZEL, 'daten', 'sfx', name))
    x = x.astype(float)[int(von * r):int(bis * r)]
    n = int(len(x) * RATE / r)
    x = np.interp(np.arange(n) * r / RATE, np.arange(len(x)), x)
    x -= x.mean()
    ein, aus = int(0.01 * RATE), int(0.25 * RATE)
    x[:ein] *= np.linspace(0, 1, ein); x[-aus:] *= np.linspace(1, 0, aus)
    return x / np.abs(x).max() * laut

def datei(name, laut=0.45, bis=None, hoeher=1.0):
    """Ganzes Geraeusch aus daten/sfx (Kenney, CC0); hoeher > 1 = hoeher und kuerzer abspielen"""
    from scipy.io import wavfile
    r, x = wavfile.read(os.path.join(WURZEL, 'daten', 'sfx', name))
    x = x.astype(float)
    if bis: x = x[:int(bis * r)]
    n = int(len(x) * RATE / r / hoeher)
    x = np.interp(np.arange(n) * r * hoeher / RATE, np.arange(len(x)), x)
    x -= x.mean()
    aus = min(len(x) // 3, int(0.03 * RATE))
    x[-aus:] *= np.linspace(1, 0, aus)
    return x / np.abs(x).max() * laut

# Geraeusche aus echten Aufnahmen (siehe daten/sfx/QUELLEN.txt); Glocke 381 Hz -> C5 E5 G5 C6
GL = 381.0
sfx = {
    'GLOCKE1': datei('glocke.wav', 0.5, 0.9, freq('C5') / GL), 'GLOCKE2': datei('glocke.wav', 0.5, 0.9, freq('E5') / GL),
    'GLOCKE3': datei('glocke.wav', 0.5, 0.9, freq('G5') / GL), 'GLOCKE4': datei('glocke.wav', 0.5, 0.9, freq('C6') / GL),
    'SPRUNG': datei('sprung.wav', 0.35),
    'STERN': datei('stern.wav', 0.4),
    'HERZ': datei('herz.wav', 0.4),
    'AUTSCH': datei('autsch.wav', 0.55),
    'KLICK': datei('klick.wav', 0.35),
    'OK': datei('ok.wav', 0.4),
    'TRUHE': datei('truhe.wav', 0.5),
    'ZIEL': datei('ziel.wav', 0.5),
    'SCHADE': datei('schade.wav', 0.45),
    'BREMS': datei('brems.wav', 0.35),
    'SCHELLEN': aufnahme('schlittenglocken.wav', 2.30, 4.70),
}
for nm in ('GLOCKE1', 'GLOCKE3', 'SCHELLEN'):     # zum Anhoeren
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

# Merles Winterflitzer – weitere Musikstuecke (eigene Kompositionen), eins je Strecke und Stimmung.
# Erzeugt daten/MUSIK1.RAW .. MUSIK9.RAW (8 Bit signed, 22222 Hz, Endlosschleife) und shots/musikN.wav.
# MUSIK.RAW (Titel und Eissee) kommt weiter aus musik.py.
#
# Notenschrift: je Takt eine Zeile mit 8 Achteln (im 3/4-Takt 6): 'C5 . E5 - G5 ...'
#   '.' = Pause, '-' = Ton halten; H = h, B = b, F#5 usw.
# Akkorde je Takt: 'C', 'Am', 'F G' (zwei Haelften), 'H' = H-Dur, 'Hm' = h-Moll.
import os, wave
import numpy as np

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)
RATE = 22222
NOTEN = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'H': 11, 'B': 10}
rng = np.random.default_rng(11)


def midi(n):
    name, rest = n[0], n[1:]
    h = NOTEN[name]
    if rest.startswith('#'):
        h += 1; rest = rest[1:]
    return 12 * (int(rest) + 1) + h


def hz(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def akkord(name):
    """'Am' -> (Grundton-Klasse, [Terz, Quinte] als Halbtonabstaende)"""
    moll = name.endswith('m')
    wurzel = name[:-1] if moll else name
    h = NOTEN[wurzel[0]] + (1 if '#' in wurzel else 0)
    return h, [0, 3 if moll else 4, 7]


def huelle(n, a=0.004, d=0.5, s=0.5, r=0.03):
    t = np.arange(n) / RATE
    e = np.minimum(1, t / a) * (s + (1 - s) * np.exp(-t / max(d * n / RATE, 1e-3) * 3))
    rn = min(n, int(r * RATE))
    e[n - rn:] *= np.linspace(1, 0, rn)
    return e


def welle(art, f, n):
    t = np.arange(n) / RATE
    ph = np.cumsum(np.full(n, f) / RATE)
    if art == 'lead':        # Rechteck 25 % mit Vibrato
        vib = 1 + 0.004 * np.sin(t * 2 * np.pi * 6) * np.minimum(1, t / 0.15)
        ph = np.cumsum(f * vib / RATE)
        return np.where(ph % 1 < 0.25, 1.0, -1.0) * huelle(n, d=0.5, s=0.6)
    if art == 'hell':        # schmales Rechteck, glitzernd
        return np.where(ph % 1 < 0.125, 1.0, -1.0) * huelle(n, d=0.4, s=0.5)
    if art == 'pizz':        # kurz gezupft
        return np.where(ph % 1 < 0.5, 1.0, -1.0) * np.exp(-t * 14) * np.minimum(1, t * 300)
    if art == 'spieluhr':    # Spieluhr: Sinus mit Obertoenen, klingt aus
        return (np.sin(2 * np.pi * ph) + 0.3 * np.sin(4 * np.pi * ph) * np.exp(-t * 6)
                + 0.12 * np.sin(6.02 * np.pi * ph) * np.exp(-t * 10)) * np.exp(-t * 2.2) * np.minimum(1, t * 500)
    if art == 'floete':      # weiches Dreieck
        vib = 1 + 0.005 * np.sin(t * 2 * np.pi * 5) * np.minimum(1, t / 0.25)
        ph = np.cumsum(f * vib / RATE)
        return (4 * np.abs(ph % 1 - 0.5) - 1) * huelle(n, a=0.02, d=0.9, s=0.8)
    if art == 'bass':
        return (4 * np.abs(ph % 1 - 0.5) - 1) * huelle(n, d=0.8, s=0.8)
    if art == 'zupfbass':
        return (4 * np.abs(ph % 1 - 0.5) - 1) * np.exp(-t * 7) * np.minimum(1, t * 300)
    if art == 'arp':
        return np.where(ph % 1 < 0.5, 1.0, -1.0) * huelle(n, d=0.15, s=0.15)
    raise ValueError(art)


def spur(zeilen, takt):
    ev = []
    for z in zeilen:
        t = z.split()
        assert len(t) == takt, z
        ev.extend(t)
    return ev


def melodie(ev, art, laut, achtel):
    n_a = int(achtel * RATE)
    out = np.zeros(len(ev) * n_a)
    i = 0
    while i < len(ev):
        e = ev[i]
        if e in ('.', '-'):
            i += 1; continue
        lang = 1
        while i + lang < len(ev) and ev[i + lang] == '-':
            lang += 1
        n = lang * n_a - int(0.012 * RATE)
        if art == 'spieluhr':     # ausklingen lassen (ueber die naechsten Noten)
            n = min(len(out) - i * n_a, int(1.2 * RATE))
        out[i * n_a:i * n_a + n] += welle(art, hz(midi(e)), n) * laut
        i += lang
    return out


def haelften(akk, takt):
    t = akk.split()
    return [t[0] if len(t) == 1 or k < takt // 2 else t[1] for k in range(takt)]


def bass_spur(akkorde, takt, achtel, art, muster):
    n_a = int(achtel * RATE)
    out = np.zeros(len(akkorde) * takt * n_a)
    for b, akk in enumerate(akkorde):
        for k, a in enumerate(haelften(akk, takt)):
            m = muster[k]
            if m == '.':
                continue
            h, iv = akkord(a)
            grund = 36 + h if h <= 5 else 24 + h          # zwischen F1 und E2+
            ton = grund + (7 if m == '5' else 12 if m == '8' else 0)
            lang = 1
            while k + lang < takt and muster[k + lang] == '-':
                lang += 1
            n = lang * n_a - int(0.01 * RATE)
            p = (b * takt + k) * n_a
            out[p:p + n] += welle(art, hz(ton), n)
    return out


def arp_spur(akkorde, takt, achtel, laut, sechzehntel=False, oktave=5, art='arp'):
    teil = 2 if sechzehntel else 1
    n_t = int(achtel * RATE / teil)
    out = np.zeros(len(akkorde) * takt * teil * n_t)
    folge = [0, 1, 2, 1] if not sechzehntel else [0, 1, 2, 3, 2, 1, 0, 1]
    for b, akk in enumerate(akkorde):
        for k, a in enumerate(haelften(akk, takt)):
            h, iv = akkord(a)
            toene = [12 * (oktave + 1) - 12 + h + i for i in iv] + [12 * (oktave + 1) + h]
            for u in range(teil):
                idx = (k * teil + u)
                ton = toene[folge[idx % len(folge)] % len(toene)]
                n = n_t - int(0.004 * RATE)
                p = ((b * takt + k) * teil + u) * n_t
                out[p:p + n] += welle(art, hz(ton), n) * laut
    return out


# ---------- Schlagzeug ----------
def kick():
    n = int(0.09 * RATE); t = np.arange(n) / RATE
    f = 120 * np.exp(-t * 30) + 45
    return np.sin(2 * np.pi * np.cumsum(f) / RATE) * np.exp(-t * 28)
def hat(lang=0.03):
    n = int(lang * RATE)
    return rng.uniform(-1, 1, n) * np.exp(-np.arange(n) / RATE * (140 if lang < 0.05 else 40))
def snare():
    n = int(0.12 * RATE); t = np.arange(n) / RATE
    return (rng.uniform(-1, 1, n) * 0.8 + 0.4 * np.sin(2 * np.pi * 190 * t)) * np.exp(-t * 30)
def schelle():
    n = int(0.09 * RATE); t = np.arange(n) / RATE
    x = rng.uniform(-1, 1, n)
    x = x - np.concatenate([[0], x[:-1]])          # hell
    return x * (0.6 + 0.4 * np.sin(2 * np.pi * 28 * t)) * np.exp(-t * 30) * 0.7
def tom(f0=160):
    n = int(0.15 * RATE); t = np.arange(n) / RATE
    return np.sin(2 * np.pi * np.cumsum(f0 * np.exp(-t * 6)) / RATE) * np.exp(-t * 16)

STILE = {   # je Achtel im Takt: k = Kick, s = Snare, h = Hihat, H = lange Hihat, j = Schellen, t = Tom
    'treibend': ['kh', 'h', 'sh', 'h', 'kh', 'kh', 'sh', 'h'],
    'galopp':   ['kh', 'h', 'sh', 'kh', 'kh', 'h', 'sh', 'kh'],
    'schellen': ['kj', 'j', 'sj', 'j', 'kj', 'j', 'sj', 'j'],
    'leicht':   ['k', 'h', '', 'h', 's', 'h', '', 'h'],
    'nacht':    ['k', '', 'h', '', 's', '', 'h', 'h'],
    'held':     ['kh', 'h', 'sh', 'h', 'kh', 'kh', 'sh', 'th'],
    'walzer':   ['', '', '', '', '', ''],
}

def schlagzeug(stil, takte, takt, achtel, sechzehntel_hats=False):
    n_a = int(achtel * RATE)
    out = np.zeros(takte * takt * n_a)
    muster = STILE[stil]
    for b in range(takte):
        for k in range(takt):
            p = (b * takt + k) * n_a
            def add(x, l, off=0):
                q = p + off
                e = min(len(out), q + len(x)); out[q:e] += x[:e - q] * l
            m = muster[k % len(muster)]
            if 'k' in m: add(kick(), 0.30)
            if 's' in m: add(snare(), 0.13)
            if 'h' in m: add(hat(), 0.05)
            if 'H' in m: add(hat(0.1), 0.05)
            if 'j' in m: add(schelle(), 0.10)
            if 't' in m: add(tom(), 0.18)
            if sechzehntel_hats: add(hat(), 0.03, n_a // 2)
        if stil == 'held' and b % 8 == 7:          # kleiner Tom-Wirbel am Ende jeder Periode
            for u in range(4):
                q = (b * takt + 4) * n_a + u * n_a
                x = tom(200 - u * 25); e = min(len(out), q + len(x)); out[q:e] += x[:e - q] * 0.16
    return out


def stueck(nr, name, bpm, A, B, akk_a, akk_b, stil, lead='lead', takt=8, bass='bass', bass_muster='1.15.51.',
           arp16=False, echo=0.07, arp_laut=0.06, lead_laut=0.26, zweite_stimme=None, sechzehntel_hats=False):
    achtel = 60.0 / bpm / 2
    lead_ev = spur(A + B + A + B, takt)
    akk = (akk_a + akk_b) * 2
    mix = melodie(lead_ev, lead, lead_laut, achtel)
    if echo:
        mix += melodie(['.'] + lead_ev[:-1], 'hell', echo, achtel)
    if zweite_stimme:   # zweite Stimme im zweiten Durchgang (Oktave tiefer, weich)
        tief = [e if e in '.-' else e[:-1] + str(int(e[-1]) - 1) for e in spur(A + B, takt)]
        mix += melodie(['.'] * len(tief) + tief, zweite_stimme, 0.10, achtel)
    mix += bass_spur(akk, takt, achtel, bass, bass_muster) * 0.30
    # Arpeggio: im ersten Durchgang nur im B-Teil, im zweiten durchgehend
    arp = arp_spur(akk, takt, achtel, arp_laut, arp16)
    hälfte = len(akk_a) * takt * int(achtel * RATE)
    arp[:hälfte] = 0
    mix += arp
    if stil:
        mix += schlagzeug(stil, len(akk), takt, achtel, sechzehntel_hats)
    mix = np.tanh(mix * 1.1) * 0.9
    mix = mix / max(1e-6, np.abs(mix).max()) * 0.67     # wie MUSIK.RAW: Spitze um 85
    roh = np.clip(mix * 127, -127, 127).astype(np.int8)
    roh.tofile(os.path.join(WURZEL, 'daten', f'MUSIK{nr}.RAW'))
    os.makedirs(os.path.join(WURZEL, 'shots'), exist_ok=True)
    with wave.open(os.path.join(WURZEL, 'shots', f'musik{nr}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
        w.writeframes((roh.astype(np.int16) + 128).astype(np.uint8).tobytes())
    print(f"MUSIK{nr}.RAW  {name:22s} {len(roh) / RATE:5.1f} s")


# =================== die Stuecke ===================

# 1 Winterwald: flott in G-Dur, mit Schlittenschellen
stueck(1, "Winterwald", 150,
    ["D5 . G5 . G5 A5 H5 G5", "A5 . D5 . . . D5 .", "E5 . G5 . C6 . H5 A5", "A5 - F#5 . D5 . . .",
     "D5 . G5 . G5 A5 H5 D6", "E6 . H5 . G5 . E5 .", "C6 . A5 . D6 . F#5 .", "G5 - - . . . D5 ."],
    ["E5 . G5 . C6 - E6 .", "D6 . H5 . G5 - . .", "A5 . C6 . E6 . C6 A5", "F#5 - A5 . D6 - . .",
     "E6 D6 C6 . G5 . E5 .", "D6 C6 H5 . G5 . D5 .", "E5 G5 C6 . A5 . F#5 .", "G5 - - - . . . ."],
    ['G', 'G', 'C', 'D', 'G', 'Em', 'C D', 'G'], ['C', 'G', 'Am', 'D', 'C', 'G', 'Am D', 'G'],
    'schellen', bass_muster='1.5.1.5.')

# 2 Kristallhoehle: geheimnisvoll-verspielt in d-Moll, glitzernde Sechzehntel
stueck(2, "Kristallhoehle", 138,
    ["D5 . A5 . F5 . E5 D5", "E5 . G5 . C6 - . .", "D6 . C6 . B5 . A5 G5", "A5 - - . E5 . . .",
     "D5 . A5 . F5 . A5 D6", "C6 . G5 . E5 . C6 .", "D6 . F6 . D6 . B5 .", "A5 - - - C#6 - - ."],
    ["F5 . B5 . D6 . F6 -", "E6 . C6 . A5 . F5 .", "G5 . C6 . E6 . G6 .", "F6 - D6 - A5 . . .",
     "D6 . B5 . D6 F6 B5 .", "A5 . F5 . C6 . A5 .", "B5 . D6 . G5 . F5 E5", "C#6 - - . E5 - A5 ."],
    ['Dm', 'C', 'B', 'C', 'Dm', 'C', 'B', 'A'], ['B', 'F', 'C', 'Dm', 'B', 'F', 'Gm', 'A'],
    'nacht', lead='hell', arp16=True, echo=0.09, arp_laut=0.07, lead_laut=0.24, bass_muster='1--5..1.')

# 3 Grosse Abfahrt: schnell und treibend in F-Dur
stueck(3, "Grosse Abfahrt", 164,
    ["F5 F5 A5 . C6 . A5 .", "G5 G5 E5 . C5 . . C5", "D5 D5 F5 . A5 . D6 .", "D6 - C6 . B5 . A5 .",
     "F5 F5 A5 . C6 . F6 .", "E6 . C6 . G5 . E6 .", "D6 . B5 . E6 . G6 .", "F6 - - . . . C6 ."],
    ["A5 . D6 . F6 . D6 .", "B5 . D6 . F6 . D6 .", "C6 . F6 . A6 . F6 .", "E6 - - . G6 - - .",
     "F6 E6 D6 . A5 . D6 .", "F6 E6 D6 . B5 . D6 .", "G6 F6 E6 D6 B5 . G5 .", "C6 - - . E6 - - ."],
    ['F', 'C', 'Dm', 'B', 'F', 'C', 'B C', 'F'], ['Dm', 'B', 'F', 'C', 'Dm', 'B', 'Gm', 'C'],
    'treibend', bass_muster='1818181 8'.replace(' ', '.'), sechzehntel_hats=True)

# 4 Bobbahn: Galopp in A-Dur
stueck(4, "Bobbahn", 172,
    ["E5 . A5 C#6 E6 . C#6 A5", "E6 . C#6 A5 E5 . . .", "F#5 . A5 D6 F#6 . D6 A5", "G#5 . H5 E6 G#6 - . .",
     "E5 . A5 C#6 E6 . A6 .", "F#6 . C#6 . A5 . F#5 .", "D6 . F#6 . E6 . G#6 .", "A6 - - . E6 . A5 ."],
    ["F#6 . E6 D6 A5 . F#5 .", "E6 . C#6 A5 E5 . . .", "G#5 . H5 . E6 . G#6 .", "A6 . E6 . C#6 . A5 .",
     "F#6 . A6 . F#6 . D6 .", "E6 . C#6 . A5 . C#6 .", "H5 . E6 . G#6 . H6 .", "A6 . G#6 . F#6 . E6 ."],
    ['A', 'A', 'D', 'E', 'A', 'F#m', 'D E', 'A'], ['D', 'A', 'E', 'A', 'D', 'A', 'E', 'E'],
    'galopp', lead_laut=0.24, bass_muster='1.51.51.')

# 5 Polarlicht-Nacht: vertraeumt, aber mit Schwung, D-Dur
stueck(5, "Polarlicht-Nacht", 128,
    ["F#5 - A5 . D6 - . .", "F#6 - D6 . H5 - . .", "G5 - H5 . D6 - E6 .", "C#6 - - . A5 - . .",
     "F#5 - A5 . D6 - F#6 .", "F#6 - E6 . D6 - H5 .", "E6 - G6 . E6 . C#6 .", "D6 - - - . . . ."],
    ["H5 . D6 . G6 - - .", "A6 . F#6 . D6 - - .", "G6 . E6 . H5 . G6 .", "F#6 - E6 - C#6 - . .",
     "H5 . D6 . G6 . H6 .", "A6 - F#6 - D6 - . .", "G6 . F#6 . E6 . D6 .", "C#6 - E6 - A6 - . ."],
    ['D', 'Hm', 'G', 'A', 'D', 'Hm', 'Em A', 'D'], ['G', 'D', 'Em', 'A', 'G', 'D', 'Em', 'A'],
    'nacht', lead='floete', arp16=True, echo=0.08, arp_laut=0.07, lead_laut=0.30, bass_muster='1--5--1.')

# 6 Nordwind-Jagd: heldenhaft in e-Moll / G-Dur
stueck(6, "Nordwind-Jagd", 168,
    ["E5 . G5 . H5 . E6 .", "E6 D6 C6 . G5 . E5 .", "D5 . G5 . H5 . D6 .", "F#6 - D6 . A5 . . .",
     "E5 . G5 . H5 . E6 G6", "G6 F#6 E6 . C6 . G5 .", "A5 . C6 . D#6 . F#6 .", "E6 - - . H5 . E5 ."],
    ["G5 . C6 . E6 - - .", "D6 . H5 . G5 - - .", "F#5 . A5 . D6 . F#6 .", "E6 - - . . . H5 .",
     "C6 . E6 . G6 - E6 .", "D6 . G6 . H6 - G6 .", "A6 . F#6 . D6 . A5 .", "F#6 - G6 - A6 - . ."],
    ['Em', 'C', 'G', 'D', 'Em', 'C', 'Am H', 'Em'], ['C', 'G', 'D', 'Em', 'C', 'G', 'D', 'D'],
    'held', bass_muster='18181818', sechzehntel_hats=True)

# 7 Knopfs Erzaehlungen: ruhiger Walzer, Spieluhr, etwas wehmuetig (a-Moll)
stueck(7, "Erzaehlung (Knopf)", 104,
    ["E5 - - A5 - H5", "C6 - - A5 - -", "G5 - - E5 - G5", "D5 - - - - -",
     "E5 - - A5 - C6", "H5 - A5 F5 - -", "D5 - F5 E5 - G#5", "A5 - - - - -"],
    ["A5 - - C6 - -", "G5 - - E5 - -", "D5 - E5 F5 - G5", "E5 - - - - -",
     "F5 - - A5 - C6", "E6 - - D6 - C6", "H5 - A5 G#5 - H5", "A5 - - - - -"],
    ['Am', 'F', 'C', 'G', 'Am', 'F', 'Dm E', 'Am'], ['F', 'C', 'G', 'Am', 'F', 'C', 'Dm E', 'Am'],
    'walzer', lead='spieluhr', takt=6, bass='zupfbass', bass_muster='1.5.5.', echo=0, arp_laut=0.035,
    lead_laut=0.30, zweite_stimme='floete')

# 8 Pinos Huetten: gemuetlich und verspielt, F-Dur, gezupft
stueck(8, "Pinos Huette", 116,
    ["C5 . F5 . A5 . F5 .", "G5 . E5 . C5 . . .", "D5 . F5 . A5 . D6 .", "C6 . . . G5 . . .",
     "C5 . F5 . A5 . C6 .", "H5 . G5 . E5 . G5 .", "B5 . A5 . G5 . E5 .", "F5 . . . . . C5 ."],
    ["A5 . A5 . C6 . A5 .", "G5 . G5 . E5 . . .", "F5 . F5 . A5 . F5 .", "E5 . . . G5 . . .",
     "A5 . C6 . F6 . C6 .", "D6 . H5 . G5 . E5 .", "D5 . E5 . G5 . E5 .", "F5 . . . . . . ."],
    ['F', 'C', 'Dm', 'C', 'F', 'C', 'B C', 'F'], ['F', 'C', 'F', 'C', 'F', 'G', 'C', 'F'],
    'leicht', lead='pizz', bass='zupfbass', bass_muster='1.5.1.5.', echo=0.05, lead_laut=0.32)

# 9 Schatz und Fest: feierlich in C-Dur
stueck(9, "Fest", 150,
    ["G5 . C6 . E6 . G6 .", "E6 . C6 . A5 . E5 .", "F5 . A5 . C6 . F6 .", "D6 - - . H5 - - .",
     "C6 . E6 . G6 . C7 .", "A6 . E6 . C6 . A5 .", "F5 A5 C6 F6 D6 H5 G5 D6", "C6 - - . G5 . C6 ."],
    ["A5 . C6 . F6 - - .", "E6 . C6 . G5 - - .", "D6 . H5 . G5 . H5 .", "C6 - E6 - G6 - . .",
     "A6 . G6 . F6 . E6 .", "G6 . E6 . C6 . G5 .", "F6 . E6 . D6 . H5 .", "C6 - - - . . . ."],
    ['C', 'Am', 'F', 'G', 'C', 'Am', 'F G', 'C'], ['F', 'C', 'G', 'C', 'F', 'C', 'G', 'C'],
    'treibend', bass_muster='1.5.1.5.')

# ---------- zwei alte Weihnachtslieder (gemeinfrei, eigene Bearbeitung) ----------
# 10 Jingle Bells (James Lord Pierpont, 1857): beim Weihnachtsmann, mit Schlittenschellen
stueck(10, "Jingle Bells", 150,
    ["E5 - E5 - E5 - - -", "E5 - E5 - E5 - - -", "E5 - G5 - C5 - - D5", "E5 - - - - - - .",
     "F5 - F5 - F5 - - F5", "F5 - E5 - E5 - E5 E5", "E5 - D5 - D5 - E5 -", "D5 - - - G5 - - -"],
    ["E5 - E5 - E5 - - -", "E5 - E5 - E5 - - -", "E5 - G5 - C5 - - D5", "E5 - - - - - - .",
     "F5 - F5 - F5 - F5 -", "F5 - E5 - E5 - E5 E5", "G5 - G5 - F5 - D5 -", "C5 - - - - - - ."],
    ['C', 'C', 'C', 'C', 'F', 'C', 'D', 'G'], ['C', 'C', 'C', 'C', 'F', 'C', 'G', 'C'],
    'schellen', lead='lead', bass_muster='1.5.1.5.', echo=0.08, lead_laut=0.28)

# 11 Stille Nacht (Franz Xaver Gruber, 1818): Maerchen-Anfang und Schluss, als Spieluhr
stueck(11, "Stille Nacht", 92,
    ["G5 - - A5 G5 -", "E5 - - - - -", "G5 - - A5 G5 -", "E5 - - - - -",
     "D6 - - - D6 -", "H5 - - - - -", "C6 - - - C6 -", "G5 - - - - -",
     "A5 - - - A5 -", "C6 - - H5 A5 -", "G5 - - A5 G5 -", "E5 - - - - -"],
    ["A5 - - - A5 -", "C6 - - H5 A5 -", "G5 - - A5 G5 -", "E5 - - - - -",
     "D6 - - - D6 -", "F6 - - D6 H5 -", "C6 - - - - -", "E6 - - - - -",
     "C6 - - G5 E5 -", "G5 - - F5 D5 -", "C5 - - - - -", "C5 - - - - -"],
    ['C', 'C', 'C', 'C', 'G', 'G', 'C', 'C', 'F', 'F', 'C', 'C'], ['F', 'F', 'C', 'C', 'G', 'G', 'C', 'C', 'C', 'G', 'C', 'C'],
    'walzer', lead='spieluhr', takt=6, bass='zupfbass', bass_muster='1.5.5.', echo=0, arp_laut=0.03,
    lead_laut=0.32, zweite_stimme='floete')

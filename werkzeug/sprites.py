# Merles Winterflitzer – Palette und Pixel-Figuren.
# Erzeugt src/gen_sprites.h und shots/sprites_vorschau.png (8x vergroessert).
import os, sys
from PIL import Image

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)

# Feste Farben 0..63 (VGA 6 Bit). 64..255 setzt das Spiel selbst (Himmel, Polarlicht).
FARBEN = {
    'schwarz': (0, 0, 0), 'weiss': (63, 63, 63), 'schnee2': (50, 55, 62), 'eis1': (44, 56, 63),
    'eis2': (30, 46, 58), 'eis3': (18, 30, 46), 'linie': (8, 8, 20), 'haut': (63, 49, 41),
    'haut2': (55, 39, 33), 'haar': (50, 37, 22), 'haar2': (38, 25, 13), 'jacke': (34, 6, 15),
    'jackep': (63, 20, 42), 'hose': (56, 20, 38), 'hose2': (42, 12, 27), 'kufe': (44, 46, 50),
    'schuhb': (10, 14, 38), 'rot': (58, 10, 10), 'mund': (48, 16, 20), 'wange': (63, 38, 42),
    'gelb': (63, 57, 12), 'orange': (63, 40, 6), 'herz': (62, 10, 20), 'tanne': (8, 32, 20),
    'tanne2': (4, 20, 12), 'holz': (38, 23, 11), 'holz2': (25, 14, 6), 'grau': (32, 34, 38),
    'grau2': (20, 22, 26), 'gold': (63, 50, 10), 'gold2': (44, 30, 4), 'lila': (40, 18, 52),
    'gruen': (18, 50, 22), 'blau': (14, 26, 56), 'tuerkis': (16, 52, 56), 'braun': (30, 18, 10),
    'karotte': (63, 30, 4), 'dunkel': (3, 5, 14), 'rosa': (63, 44, 54), 'schnee3': (40, 46, 56),
}
NAMEN = list(FARBEN)
IDX = {n: i for i, n in enumerate(NAMEN)}

ZEICHEN = {
    'k': 'linie', 'H': 'haar', 'h': 'haar2', 'S': 'haut', 's': 'haut2', 'E': 'linie', 'm': 'mund',
    'b': 'wange', 'J': 'jacke', 'P': 'jackep', 'Q': 'hose', 'q': 'hose2', 'W': 'weiss',
    'U': 'schuhb', 'R': 'rot', 'B': 'kufe', 'Y': 'gelb', 'O': 'orange', 'r': 'herz', 'w': 'schnee2',
    'i': 'eis1', 'I': 'eis2', 'd': 'eis3', 'T': 'tanne', 't': 'tanne2', 'L': 'holz', 'l': 'holz2',
    'G': 'grau', 'g': 'grau2', 'X': 'gold', 'x': 'gold2', 'K': 'karotte', 'V': 'lila', 'n': 'braun',
    'C': 'tuerkis', 'D': 'dunkel', 'Z': 'rosa', 'c': 'schnee3',
}

KOPF = [
    "........kkkkk.......",
    "......kkHHHHHkk.....",
    ".....kHHHHHHHHHk....",
    "....kHHHHHHHHHHHk...",
    "...kHHHHHHHHHHHHHk..",
    "...kHHHHHHHHHHHHHk..",
    "..kHHHHHHHHSHHSHHHk.",
    "..kHHHHHHSSSSSSSSHk.",
    "..kHHHhHSSSSSSESSSk.",
    "..kHHHhHSSSSSSESSSk.",
    "..kHHHhHSSSSbSSSSbk.",
    "..kHHhHHhSSSSSSmmSk.",
    "..kHHhHHhkSSSSSSSk..",
    "..kHHhHHhhkkSSSkk...",
]
JACKE = [
    "..kHhHHJJJJJJJJk....",
    "..kHhHJPJJPJJJPJk...",
    "..kHhJJJJJJPJJJJJk..",
    "...khJPJJPJJJJPJJJkk",
    "...kJJJJJJJPJJJJPJSk",
    "...kJPJJPJJJJJJJJkk.",
    "...kJJJJJJJPJJPJk...",
    "...kJJPJJPJJJJJJk...",
    "....kkkkkkkkkkkk....",
]
BEINE1 = [
    "....kQQQqkkQQQQk....",
    "....kQQQqk.kQQQQk...",
    "...kQQQqk...kQQQQk..",
    "..kQQQqk.....kQQQk..",
    ".kWWWWk.......kWWWk.",
    "kWURUWWk.....kWURUWk",
    "kWWWWWWk.....kWWWWWk",
    ".kBBBBBBk...kBBBBBBk",
]
BEINE2 = [
    ".....kQQQQQQQk......",
    ".....kQQQqQQQk......",
    ".....kQQqkQQQk......",
    ".....kQQqkkQQk......",
    "....kWWWk.kWWWk.....",
    "...kWURUWkWURUWk....",
    "...kWWWWWkWWWWWk....",
    "...kBBBBBBkBBBBBBk..",
]
# Sprung: Arme hoch, Beine angezogen
JACKE_SPRUNG = [
    "..kHhHHJJJJJJJJk.kk.",
    "..kHhHJPJJPJJJPJkSk.",
    "..kHhJJJJJJPJJJJJk..",
    "...khJPJJPJJJJPJJk..",
    "...kJJJJJJJPJJJJk...",
    "...kJPJJPJJJJJJJk...",
    "...kJJJJJJJPJJPJk...",
    "...kJJPJJPJJJJJJk...",
    "....kkkkkkkkkkkk....",
]
BEINE_SPRUNG = [
    "....kQQQQQQQQQQk....",
    "...kQQQqkkkqQQQQk...",
    "..kWWWWk...kWWWWk...",
    ".kWURUWWk.kWURUWWk..",
    ".kWWWWWWk.kWWWWWWk..",
    "..kBBBBBBk.kBBBBBBk.",
]
# Ducken: Kopf tief, Knie gebeugt (kompakt, 20 Zeilen)
DUCK = [
    "........kkkkk.......",
    "......kkHHHHHkk.....",
    ".....kHHHHHHHHHk....",
    "....kHHHHHHHHHHHk...",
    "...kHHHHHHSHHSHHHk..",
    "...kHHHHHSSSSSSSHk..",
    "..kHHHhHSSSSSSESSSk.",
    "..kHHHhHSSSSbSSSSbk.",
    "..kHHhHHhSSSSSSmmSk.",
    "..kHHhHJJkkSSSSSkk..",
    "..kHhJJPJJJPJJJJPJkk",
    "..khJPJJJPJJJJPJJJSk",
    "...kJJJPJJJJPJJJJkk.",
    "...kJPJJJPJJJJPJk...",
    "...kkkkkkkkkkkkkk...",
    "..kQQQQQQQQQQQQQk...",
    "..kQQQqkkkkkqQQQQk..",
    ".kWWWWWk....kWWWWWk.",
    ".kWURUWWk...kWURUWWk",
    ".kBBBBBBBk..kBBBBBBBk",
]
# Autsch: erschrocken, Arme hoch, Augen zu
KOPF_AUTSCH = list(KOPF)
KOPF_AUTSCH[8] = "..kHHHhHSSSSSkkkSSk."
KOPF_AUTSCH[9] = "..kHHHhHSSSSSSSSSSk."
KOPF_AUTSCH[11] = "..kHHhHHhSSSSSSkmSk."
KOPF_AUTSCH[12] = "..kHHhHHhkSSSSSkSk.."
# Winken (Titel/Ziel): von vorn waere viel Arbeit -> seitlich mit hochgerissenem Arm
JACKE_WINK = [
    "..kHhHHJJJJJJJJk.kSk",
    "..kHhHJPJJPJJJPJkJk.",
    "..kHhJJJJJJPJJJJJk..",
    "...khJPJJPJJJJPJk...",
    "...kJJJJJJJPJJJJk...",
    "...kJPJJPJJJJJJJk...",
    "...kJJJJJJJPJJPJk...",
    "...kJJPJJPJJJJJJk...",
    "....kkkkkkkkkkkk....",
]

def pad(rows, w=21):
    return [r.ljust(w, '.') for r in rows]

MERLE = {
    'lauf1': pad(KOPF + JACKE + BEINE1),
    'lauf2': pad(KOPF + JACKE + BEINE2),
    'sprung': pad(KOPF + JACKE_SPRUNG + BEINE_SPRUNG),
    'duck': pad(DUCK),
    'autsch': pad(KOPF_AUTSCH + JACKE_SPRUNG + BEINE2),
    'wink': pad(KOPF + JACKE_WINK + BEINE2),
}

# Merle auf dem Schlitten (sitzend), Kufen unten
SCHLITTEN = pad(KOPF + [
    "..kHhHHJJJJJJJJk....",
    "..kHhHJPJJPJJJPJk...",
    "..kHhJJJJJJPJJJJJk..",
    "...khJPJJPJJJJPJJJkk",
    "...kJJJJJJJPJJJJPJSk",
    "...kJPJJPJJJJJJJJkk.",
    "...kJJJJJJPkkkkkkkkkk",
    "...kJJPJJPkQQQQQQWWWk",
    "..kLLLLLLLLLLLLLLLWWk",
    "..kLlLLlLLLlLLLlLLLk.",
    "...kkkkkkkkkkkkkkkk..",
    "....kGk.......kGk....",
    "kGGGGGGGGGGGGGGGGGGk.",
    ".kkkkkkkkkkkkkkkkkk..",
], 21)
SCHLITTEN_DUCK = pad([
    ".....kkkkk...........",
    "...kkHHHHHkk.........",
    "..kHHHHHHHHHkkkkkkkkk",
    ".kHHHHHHSHHHkJJPJJWWk",
    ".kHHhHSSSSESkPJJJJWWk",
    ".kHHhHSSbSSmkJJPkQQWk",
    "kLLLLLLLLLLLLLLLLLLWk",
    "kLlLLlLLLlLLLlLLLlLk.",
    ".kkkkkkkkkkkkkkkkkk..",
    "..kGk.........kGk....",
    "kGGGGGGGGGGGGGGGGGGk.",
    ".kkkkkkkkkkkkkkkkkk..",
], 21)
MERLE['schlitten'] = SCHLITTEN
MERLE['schlitten_duck'] = SCHLITTEN_DUCK


# ---------- Merle von hinten (Pseudo-3D-Fahrten) ----------
HINTEN_OBEN = [
    ".......kkkkkk.......",
    ".....kkHHHHHHkk.....",
    "....kHHHHHHHHHHk....",
    "...kHHHHHHHHHHHHk...",
    "...kHHHHHHHHHHHHk...",
    "..kHHHHHHHHHHHHHHk..",
    "..kHHHHhHHHHhHHHHk..",
    "..kHHHHhHHHHhHHHHk..",
    "..kSHHHhHHHHhHHHSk..",
    "..kHHHHhHHHHhHHHHk..",
    "..kHHHhHHHHHHhHHHk..",
    "..kkHHhHHHHHHhHHkk..",
]
HINTEN_JACKE = [
    ".kJJkHhHHHHHHhHkJJk.",
    "kJPJJkHHHHHHHHkJJPJk",
    "kJJJPJkHHHHHHkJPJJJk",
    "kJJPJJJkHHHHkJJJPJJk",
    "kJPJJJPJkHHkJPJJJPJk",
    "kSkJJJJJJkkJJJJJJkSk",
    ".kkJPJJPJJJJPJJPJkk.",
    "...kJJJJPJJJJPJJk...",
    "...kJPJJJJJPJJJJk...",
    "...kkkkkkkkkkkkkk...",
]
HINTEN_JACKE_HOCH = [
    "kSk.kHhHHHHHHhHk.kSk",
    "kJk.kHHHHHHHHHHk.kJk",
    "kJJkJkHHHHHHHHkJkJJk",
    "kJPJJJkHHHHHHkJJPJk.",
    ".kJJPJJkHHHHkJPJJk..",
    "..kJJJPJkHHkJJJJk...",
    "..kJPJJJJkkJJPJJk...",
    "...kJJJJPJJJJPJJk...",
    "...kJPJJJJJPJJJJk...",
    "...kkkkkkkkkkkkkk...",
]
HINTEN_BEINE1 = [
    "...kQQQQqkkQQQQk....",
    "...kQQQQqkkQQQQk....",
    "..kQQQQqk..kQQQQk...",
    "..kQQQqk...kQQQQk...",
    ".kQQQqk.....kQQQk...",
    ".kWWWk......kWWWk...",
    "kWWWWk......kWWWWk..",
    "kRUURk......kRUURk..",
    ".kBBk........kBBk...",
]
HINTEN_BEINE2 = [r[::-1] for r in HINTEN_BEINE1]
HINTEN_BEINE_SPRUNG = [
    "...kQQQQQQQQQQQQk...",
    "...kQQQqkkkkqQQQk...",
    "...kWWWWk..kWWWWk...",
    "...kRUURk..kRUURk...",
    "....kBBk....kBBk....",
]
HINTEN_DUCK = HINTEN_OBEN[:9] + [
    "..kkJJkHHHHHHkJJkk..",
    ".kJPJJJkHHHHkJJPJJk.",
    "kSJJPJJJkkkkJJPJJJSk",
    ".kJJJPJJJPJJJJPJJk..",
    ".kkkkkkkkkkkkkkkkk..",
    "kQQQQqkkkkkkkqQQQQk.",
    "kWWWWWk.....kWWWWWk.",
    "kRUUURk.....kRUUURk.",
    ".kBBBk.......kBBBk..",
]
MERLE['h_lauf1'] = pad(HINTEN_OBEN + HINTEN_JACKE + HINTEN_BEINE1)
MERLE['h_lauf2'] = pad(HINTEN_OBEN + HINTEN_JACKE + HINTEN_BEINE2)
MERLE['h_sprung'] = pad(HINTEN_OBEN + HINTEN_JACKE_HOCH + HINTEN_BEINE_SPRUNG)
MERLE['h_duck'] = pad(HINTEN_DUCK)
SCHLITTEN_HINTEN = [
    ".kLLLLLLLLLLLLLLLLk.",
    ".klLLlLLlLLlLLlLLlk.",
    "..kkkkkkkkkkkkkkkk..",
    "..kGk..........kGk..",
    "..kGk..........kGk..",
    "..kgk..........kgk..",
]
MERLE['h_schlitten'] = pad(HINTEN_OBEN + HINTEN_JACKE[:8] + ["..kJJJPJJJJJPJJJk...", ".kQQQQQQQQQQQQQQQQk."] + SCHLITTEN_HINTEN)
MERLE['h_schlitten_duck'] = pad(HINTEN_OBEN[4:] + ["kSJJPJJJkkkkJJPJJJSk", ".kJJJPJJJPJJJJPJJk..", ".kQQQQQQQQQQQQQQQQk."] + SCHLITTEN_HINTEN)

DINGE = {
    'stern': [
        "....k....",
        "...kYk...",
        "...kYk...",
        "kkkkYkkkk",
        "kYYYYYYYk",
        ".kYYOYYk.",
        "..kYYYk..",
        ".kYYkYYk.",
        "kYkk.kkYk",
        "kk.....kk",
    ],
    'herz': [
        ".kkk.kkk.",
        "krrrkrWrk",
        "krrrrrrWk",
        "krrrrrrrk",
        ".krrrrrk.",
        "..krrrk..",
        "...krk...",
        "....k....",
    ],
    'eisbrocken': [
        "......kkkk......",
        "....kkWiiikk....",
        "...kWWiiiIIIk...",
        "..kWiiiiIIIIIk..",
        ".kWiiiiIIIIdIk..",
        ".kiiiiIIIIIddIk.",
        "kWiiiIIIIdIIdIk.",
        "kiiiiIIIIIddddIk",
        "kiiIIIIIIdddddIk",
        "kkkkkkkkkkkkkkkk",
    ],
    'schneehaufen': [
        ".......kkkkkk.........",
        ".....kkWWWWWWkk.......",
        "....kWWWWWWWWWWkkk....",
        "...kWWWWWWWWWWWWWWkk..",
        "..kWWWWWWWWWWWWWWWwwk.",
        ".kWWWWWWWWWWWWWWwwwwwk",
        "kwWWWWWWWWWWWWwwwwwccw",
        "kkkkkkkkkkkkkkkkkkkkkk",
    ],
    'stumpf': [
        "..kkWWWWWWkk..",
        ".kWWWWWWWWWWk.",
        ".klLLnLLnLLlk.",
        ".kLLnLLLLnLLk.",
        ".kLnLLLLLLnLk.",
        ".kLLLLLnLLLLk.",
        ".kLnLLLLLLnLk.",
        ".kLLLnLLLLLLk.",
        "kkLLLLLnLLLLkk",
        "kLLlkkkkkklLLk",
        "kkkk......kkkk",
    ],
    'schneemann': [
        "....kkkkkk......",
        "....kDDDDk......",
        "....kDDDDk......",
        "..kkkkkkkkkk....",
        "....kWWWWk......",
        "...kWWWWWWk.....",
        "...kWkWWkWk.....",
        "...kWWWWWKKKk...",
        "...kWkkkkWkk....",
        "....kWWWWk......",
        "..kkrrrrrrkk....",
        ".kWWWrrWWWWWk...",
        "kWWWWWrWWWWWWk..",
        "kWWWWWWWkWWWWk..",
        "kWWWWWWWWWWWcwk.",
        "kWWWWWWWkWWWcwk.",
        ".kWWWWWWWWWcwk..",
        "kWWWWWWWWWWWWcwk",
        "kWWWWWWWWWWWccwk",
        "kwWWWWWWWWWccwwk",
        ".kwwwwwwwwwwwwk.",
        "..kkkkkkkkkkkk..",
    ],
    'truhe': [
        "..kkkkkkkkkkkkkkkkkkkk..",
        ".kLLLLLLLLLLLLLLLLLLLLk.",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kXXXXXXXXXXXXXXXXXXXXXXk",
        "kxxxxxxxxxXXXxxxxxxxxxxk",
        "kLLlLLLLLkXYXkLLLLLlLLLk",
        "kLLlLLLLLkXxXkLLLLLlLLLk",
        "kLLlLLLLLLkkkLLLLLLlLLLk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kXXXXXXXXXXXXXXXXXXXXXXk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kllllllllllllllllllllllk",
        "kkkkkkkkkkkkkkkkkkkkkkkk",
    ],
    'truhe_auf': [
        "kkkkkkkkkkkkkkkkkkkkkkkk",
        "kllllllllllllllllllllllk",
        "klLLLLLLLLLLLLLLLLLLLLlk",
        "kXXXXXXXXXXXXXXXXXXXXXXk",
        "kkkkkkkkkkkkkkkkkkkkkkkk",
        "kYYWYYYYYYXYYYYYYYWYYYYk",
        "kYXYYYYWYYYYYYXYYYYYYXYk",
        "kXXXXXXXXXXXXXXXXXXXXXXk",
        "kLLlLLLLLLkkkLLLLLLlLLLk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kXXXXXXXXXXXXXXXXXXXXXXk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kLLlLLLLLLLLLLLLLLLlLLLk",
        "kllllllllllllllllllllllk",
        "kkkkkkkkkkkkkkkkkkkkkkkk",
    ],
    'tasse': [
        "..W..W..W.....",
        "...W..W..W....",
        "..W..W..W.....",
        ".kkkkkkkkkk...",
        ".knnnnnnnnkkk.",
        ".kZZZZZZZZk.k.",
        ".kZWZWZZZZk.k.",
        ".kZZZZZZZZkkk.",
        ".kZZZZZZZZk...",
        "..kZZZZZZk....",
        "...kkkkkk.....",
    ],
    'pinguin': [   # Kuscheltier aus der Truhe
        "....kkkkk.....",
        "...kDDDDDk....",
        "..kDDWWDWDk...",
        "..kDWkWWkWk...",
        "..kDWWOOWWkk..",
        ".kDDWWWWWWDk..",
        "kDDWWWWWWWWDk.",
        "kDkWWWWWWWWkDk",
        ".kkWWWWWWWWkk.",
        "..kWWWWWWWWk..",
        "..kDWWWWWWDk..",
        "...kOOkkOOk...",
        "...kkk..kkk...",
    ],
    'krone': [
        "k....k....k.....",
        "kk..kXk..kk.....",
        "kXk.kXk.kXk.....",
        "kXXkXXXkXXk.....",
        "kXXXXrXXXXk.....",
        "kXXXXXXXXXk.....",
        "kxxxxxxxxxk.....",
        "kkkkkkkkkkk.....",
    ],
    'kopf': [   # Mini-Merle fuer den Fortschrittsbalken
        "..kkkkk..",
        ".kHHHHHk.",
        "kHHHSHHHk",
        "kHHSSSESk",
        "kHhSbSSSk",
        "kHhkSSmk.",
        ".kkJPJk..",
        "...kkk...",
    ],
}

def check(name, rows):
    w = len(rows[0])
    for i, r in enumerate(rows):
        if len(r) != w:
            sys.exit(f"{name}: Zeile {i} hat {len(r)} statt {w}")
        for c in r:
            if c != '.' and c not in ZEICHEN:
                sys.exit(f"{name}: unbekanntes Zeichen {c!r}")

def bytes_von(rows):
    out = []
    for r in rows:
        for c in r:
            out.append(0 if c == '.' else IDX[ZEICHEN[c]] + 1)   # 0 = durchsichtig, sonst Farbe+1
    return out

alle = {}
for n, r in MERLE.items():
    alle['m_' + n] = r
for n, r in DINGE.items():
    alle['d_' + n] = pad(r, max(len(x) for x in r))
for n, r in alle.items():
    check(n, r)

with open(os.path.join(WURZEL, 'src', 'gen_sprites.h'), 'w', newline='\n') as f:
    f.write("/* erzeugt von werkzeug/sprites.py - nicht von Hand aendern */\n")
    f.write("enum {\n")
    for i, n in enumerate(NAMEN):
        f.write(f"    F_{n.upper()} = {i},\n")
    f.write(f"    F_ANZAHL = {len(NAMEN)}\n}};\n")
    f.write("static const unsigned char feste_farben[%d] = {\n" % (len(NAMEN) * 3))
    f.write(",".join(str(v) for n in NAMEN for v in FARBEN[n]) + "\n};\n")
    f.write("typedef struct { short w, h; const unsigned char *p; } Bild;\n")
    for n, r in alle.items():
        f.write(f"static const unsigned char px_{n}[] = {{" + ",".join(map(str, bytes_von(r))) + "};\n")
    for n, r in alle.items():
        f.write(f"static const Bild {n.upper()} = {{{len(r[0])}, {len(r)}, px_{n}}};\n")

# Vorschau
S = 8
items = list(alle.items())
W = sum(len(r[0]) + 2 for _, r in items) * S
Hh = max(len(r) for _, r in items) * S + 16
img = Image.new('RGB', (min(W, 1800), (Hh) * ((W // 1800) + 1)), (90, 140, 200))
x = y = 0
for n, r in items:
    w = (len(r[0]) + 2) * S
    if x + w > 1800:
        x = 0; y += Hh
    for j, row in enumerate(r):
        for i, c in enumerate(row):
            if c != '.':
                col = tuple(v * 255 // 63 for v in FARBEN[ZEICHEN[c]])
                for a in range(S):
                    for b in range(S):
                        img.putpixel((x + i * S + a, y + j * S + b), col)
    x += w
os.makedirs(os.path.join(WURZEL, 'shots'), exist_ok=True)
img = img.crop((0, 0, 1800, y + Hh))
img.save(os.path.join(WURZEL, 'shots', 'sprites_vorschau.png'))
print("ok", len(alle), "Bilder,", len(NAMEN), "Farben")

"""Baut dist/DAVEBOX/: Schachtel vorne/hinten, Bildschirmfotos, info.json, Anleitung, Loesung.
Braucht werkzeug/pcshot.exe (wird von build.sh vorher gebaut)."""
import os, shutil, subprocess, json, tempfile
from PIL import Image, ImageDraw, ImageFont, ImageFilter

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)
ZIEL = os.path.join(WURZEL, 'dist', 'DAVEBOX')
PCSHOT = os.path.join(HIER, 'pcshot.exe')
FONTS = 'C:/Windows/Fonts/'

def schrift(name, groesse):
    for n in (name, 'arialbd.ttf', 'DejaVuSans-Bold.ttf'):
        try: return ImageFont.truetype(FONTS + n, groesse)
        except OSError:
            try: return ImageFont.truetype(n, groesse)
            except OSError: pass
    return ImageFont.load_default()

def pcshot(args, tmp):
    subprocess.run([PCSHOT] + args, cwd=tmp, stdout=subprocess.DEVNULL, check=True)

def bildschirm(tmp, start, tick):
    d = os.path.join(tmp, f's{start}')
    os.makedirs(d, exist_ok=True)
    pcshot(['-start', str(start), d, str(tick)], tmp)
    return Image.open(os.path.join(d, f't{tick}.bmp')).convert('RGB')

def text_kontur(dr, xy, s, f, fuell, rand, breite, anker='mm'):
    dr.text(xy, s, font=f, fill=fuell, stroke_width=breite, stroke_fill=rand, anchor=anker)

def vorne(tmp):
    p = os.path.join(tmp, 'sch.bmp')
    pcshot(['-schachtel', p], tmp)
    szene = Image.open(p).convert('RGB').crop((85, 0, 235, 200)).resize((900, 1200), Image.NEAREST)
    # oben abdunkeln, damit der Titel gut lesbar ist
    schatten = Image.new('L', (900, 1200), 0)
    sd = ImageDraw.Draw(schatten)
    for y in range(420):
        sd.line([(0, y), (900, y)], fill=int(190 * (1 - y / 420) ** 1.5))
    szene = Image.composite(Image.new('RGB', (900, 1200), (6, 10, 40)), szene, schatten)
    dr = ImageDraw.Draw(szene)
    text_kontur(dr, (450, 92), 'Merles', schrift('comicbd.ttf', 120), (255, 110, 190), (40, 10, 50), 10)
    f = schrift('ariblk.ttf', 128)
    # Titel mit Eis-Verlauf
    maske = Image.new('L', (900, 1200), 0)
    ImageDraw.Draw(maske).text((450, 245), 'Winter-', font=f, fill=255, anchor='mm')
    ImageDraw.Draw(maske).text((450, 375), 'flitzer', font=f, fill=255, anchor='mm')
    kontur = maske.filter(ImageFilter.MaxFilter(25))
    szene.paste((10, 20, 70), (0, 0), kontur)
    verlauf = Image.new('RGB', (900, 1200))
    vd = ImageDraw.Draw(verlauf)
    for y in range(160, 460):
        t = (y - 160) / 300
        vd.line([(0, y), (900, y)], fill=(int(255 - 80 * t), int(255 - 30 * t), 255))
    szene.paste(verlauf, (0, 0), maske)
    # Band "Ein Wintermärchen"
    dr.rounded_rectangle([170, 448, 730, 522], 18, fill=(200, 30, 50), outline=(255, 215, 90), width=5)
    dr.text((450, 486), 'Ein Wintermärchen', font=schrift('georgiab.ttf', 50), fill=(255, 240, 200), anchor='mm')
    # Aufkleber
    import math
    cx, cy, r = 112, 112, 88
    pkt = []
    for i in range(32):
        rr = r if i % 2 == 0 else r * 0.84
        w = math.pi * 2 * i / 32
        pkt.append((cx + rr * math.cos(w), cy + rr * math.sin(w)))
    dr.polygon(pkt, fill=(255, 200, 40), outline=(150, 60, 0))
    fs = schrift('ariblk.ttf', 27)
    for i, z in enumerate(['Mit', 'Sprache', '& Musik!']):
        dr.text((cx, cy - 32 + i * 32), z, font=fs, fill=(150, 20, 30), anchor='mm')
    # Leiste unten im 90er-Stil
    dr.rectangle([0, 1110, 900, 1200], fill=(12, 14, 40))
    dr.rectangle([0, 1104, 900, 1110], fill=(255, 200, 40))
    dr.rounded_rectangle([24, 1124, 164, 1186], 10, fill=(230, 230, 240))
    dr.text((94, 1155), 'DOS', font=schrift('ariblk.ttf', 44), fill=(20, 30, 90), anchor='mm')
    dr.text((530, 1155), 'VGA  •  Sound Blaster  •  Sprachausgabe', font=schrift('arialbd.ttf', 34), fill=(230, 235, 255), anchor='mm')
    return szene

def bild_klein(b, w):
    return b.resize((b.width * 4, b.height * 4), Image.NEAREST).resize((w, w * 5 // 8), Image.LANCZOS)

def hinten(fotos):
    im = Image.new('RGB', (900, 1200))
    dr = ImageDraw.Draw(im)
    for y in range(1200):
        t = y / 1200
        dr.line([(0, y), (900, y)], fill=(int(14 + 20 * t), int(22 + 30 * t), int(70 + 50 * t)))
    import random
    rnd = random.Random(7)
    for i in range(140):
        x, y, r = rnd.randrange(900), rnd.randrange(1200), rnd.choice([1, 1, 2, 3])
        dr.ellipse([x - r, y - r, x + r, y + r], fill=(200, 215, 255))
    text_kontur(dr, (450, 62), 'Merles Winterflitzer', schrift('ariblk.ttf', 60), (235, 245, 255), (10, 20, 70), 6)
    beschr = ['Der eisige Nordwind hat die Wintersterne vom Himmel gepustet!',
              'Ohne sie findet der Weihnachtsmann nicht zu den Kindern.',
              'Flitz mit Merle über Eis und Schnee und sammle alle Sterne',
              'wieder ein – Knopf der Schneemann und Pino der Pinguin',
              'helfen dir dabei.']
    f = schrift('arialbd.ttf', 28)
    for i, z in enumerate(beschr):
        dr.text((450, 130 + i * 36), z, font=f, fill=(255, 240, 200), anchor='mm')
    # 4 Bildschirmfotos
    pos = [(40, 330), (470, 330), (40, 625), (470, 625)]
    for b, (x, y) in zip(fotos, pos):
        k = bild_klein(b, 390)
        dr.rectangle([x - 6, y - 6, x + 396, y + k.height + 6], fill=(255, 215, 90))
        im.paste(k, (x, y))
    punkte = ['7 Strecken: Eissee, Winterwald, Kristallhöhle, Abfahrt,',
              '   Bobbahn, Polarlicht-Nacht und die Nordwind-Jagd',
              '6 Hütten-Spiele: Rechnen, Wörter, Puzzle, Memory,',
              '   Sternenfang und Melodie',
              'Gesprochene Geschichte mit Weihnachtsmann am Ende',
              'Eigene Musik, Jingle Bells und Stille Nacht',
              'Mit einer Hand spielbar – Tastatur oder Gamepad',
              'Bestenliste mit 9 Plätzen']
    f2 = schrift('arialbd.ttf', 27)
    y = 900
    for z in punkte:
        if not z.startswith('   '):
            dr.text((48, y + 2), '★', font=schrift('seguisym.ttf', 28), fill=(255, 210, 60), anchor='lm')
        dr.text((86, y), z.strip(), font=f2, fill=(235, 240, 255), anchor='lm')
        y += 34
    dr.rectangle([0, 1170, 900, 1200], fill=(8, 10, 30))
    dr.text((450, 1185), 'DOS  •  VGA 320×200  •  Sound Blaster  •  1 Spieler  •  Dave 2026',
            font=schrift('arialbd.ttf', 20), fill=(170, 180, 220), anchor='mm')
    return im

def crlf(quelle, ziel):
    open(ziel, 'wb').write(open(quelle, 'rb').read().replace(b'\r', b'').replace(b'\n', b'\r\n'))

def main():
    os.makedirs(ZIEL, exist_ok=True)
    for n in os.listdir(ZIEL): os.remove(os.path.join(ZIEL, n))
    with tempfile.TemporaryDirectory(dir=os.path.join(WURZEL, 'dist')) as tmp:
        vorne(tmp).save(os.path.join(ZIEL, 'vorne.png'), optimize=True)
        szenen = [(32, 300), (4, 500), (31, 330), (12, 300), (6, 600), (1, 400)]
        b = {s: bildschirm(tmp, s, t) for s, t in szenen}
    hinten([b[4], b[31], b[6], b[12]]).save(os.path.join(ZIEL, 'hinten.png'), optimize=True)
    for i, s in enumerate([32, 4, 12, 31], 1):
        b[s].resize((640, 400), Image.NEAREST).save(os.path.join(ZIEL, f'bild{i}.png'), optimize=True)
    for n in ('ANLEITUNG.TXT', 'LOESUNG.TXT'):
        crlf(os.path.join(HIER, 'davebox', n), os.path.join(ZIEL, n))
    info = json.load(open(os.path.join(HIER, 'davebox', 'info.json'), encoding='utf8'))
    json.dump(info, open(os.path.join(ZIEL, 'info.json'), 'w', encoding='utf8'), ensure_ascii=False, indent=2)

if __name__ == '__main__':
    main()

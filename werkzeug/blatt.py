# blatt.py name ordner t1 t2 ... -> shots/name.png (2 Spalten, 2x)
import sys
from PIL import Image, ImageDraw
n, ordner, ts = sys.argv[1], sys.argv[2], sys.argv[3:]
rows = (len(ts) + 1) // 2
B = Image.new('RGB', (640, rows * 210), (40, 40, 40))
for i, t in enumerate(ts):
    im = Image.open(f'{ordner}/t{t}.bmp').convert('RGB'); x, y = (i % 2) * 320, (i // 2) * 210
    B.paste(im, (x, y)); ImageDraw.Draw(B).text((x + 2, y + 200), f"t={t}", fill=(255, 255, 0))
B.resize((1280, rows * 420), Image.NEAREST).save(f'shots/{n}.png')

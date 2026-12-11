# Merles Winterflitzer – ein Wintermärchen für DOS

Ein Winterspiel für Kinder für DOS, DOSBox und die [Dave Box](https://github.com/ProD-byte/davebox).
VGA Mode 13h (320×200), Sound Blaster (8 Bit, Auto-Init-DMA, eigener Mischer), Tastatur-Interrupt,
Joystick/Gamepad über Port 201h. Alles ist mit einer Hand spielbar.

**Herunterladen:** [MERLE.ZIP](https://github.com/ProD-byte/merles-winterflitzer/releases/latest/download/MERLE.ZIP)
(entpacken, in DOSBox `MERLE.EXE` starten).

## Ablauf
Ein Erzähler beginnt mit „Es war einmal …“: Der Nordwind hat die Wintersterne vom Himmel gepustet.
Knopf der Schneemann bittet Merle, sie wieder einzusammeln – sonst findet der Weihnachtsmann nicht zu den Kindern.

- **7 Strecken:** Eissee, Winterwald, Kristallhöhle, große Abfahrt, Bobbahn, Polarlicht-Nacht, Nordwind-Jagd
  (Pseudo-3D von hinten oder Seitenansicht; Tore, Eiszapfen, Turbo-Pfeile, Schneebälle)
- **6 Hütten-Spiele mit Pino dem Pinguin:** Rechnen, Wörter, Puzzle, Memory, Sternenfang, Melodie nachspielen
- **Erzählszenen** mit Lippensynchronität, Licht- und Wettereffekten, Kamerafahrten;
  am Ende kommt der Weihnachtsmann mit Schlitten und Rentieren
- Pino feuert während der Fahrten an
- eigene Musik für jede Strecke, dazu „Jingle Bells“ und „Stille Nacht“ (gemeinfrei, eigene Bearbeitung)
- Bestenliste mit 9 Plätzen
- Geräusche: Schlittenglocken von [Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Sleigh_bells.wav) (CC0), alle anderen von [Kenney](https://kenney.nl) (CC0) – Quellen in `daten/sfx/QUELLEN.txt`

Stufen: Leicht/Mittel/Schwer (Herzen, Tempo, Abstand der Hindernisse, Zahlenraum, Wortlänge).

## Aufbau
- `src/spiel.c`: Spiel, Seitenansicht, Menüs, Schatzrunde (plattformunabhängig)
- `src/fahrt3d.c`: Pseudo-3D-Fahrten (Segmente mit Kurven und Hügeln, Figuren skaliert)
- `src/raetsel.c`: Rätselhütten
- `src/geschichte.c`: Erzählszenen, Figuren, Regie
- `src/effekte.c`: Licht (Farbtabellen), Wetter, Schatten
- `src/beste.c`: Bestenliste
- `werkzeug/stuecke.py`: weitere Musikstücke
- `src/dosmain.c`: DOS-Teil (DJGPP)
- `src/pcshot.c`: PC-Vorschau mit Autopilot, schreibt BMP-Bilder
- `werkzeug/sprites.py`: Palette und Pixel-Figuren → `src/gen_sprites.h`
- `werkzeug/musik.py`: eigener Chiptune → `daten/MUSIK.RAW` (8 Bit signed, 22222 Hz), Geräusche → `src/gen_sfx.h`
- `src/gen_font.h`: VGA-Schrift 8×16 (aus der Demo „Getting 8 Bit“)

## Bauen
`./build.sh` → `dist/MERLE.EXE`, `dist/MUSIK.RAW`, `dist/LIESMICH.TXT`, `dist/MERLE.ZIP` (braucht DJGPP in `D:\Projekte\_werkzeuge\djgpp`, MinGW für die Vorschau).

Testoptionen: `MERLE -auto` (Autopilot), `-start n` (0–3 Strecke, 4 Schatz, 5–7 Hütten), `-bild tick` (BMP speichern), `-dauer ticks`, `-log`, `-nosound`, `-nojoy`.
Vorschau: `werkzeug/pcshot.exe ordner tick…`, `-start n`, `-cover datei.bmp`, `-hoch datei.bmp`.

## Geschichte und Sprecher

Schneemann **Knopf** erzählt die Abenteuergeschichte (der Nordwind hat die Wintersterne vom Himmel gepustet),
Pino der Pinguin begrüßt Merle in den Hütten. Alle Sätze stehen in `werkzeug/texte.py`.

Aufnehmen: `python werkzeug/sprecher.py` starten und http://127.0.0.1:8777/ öffnen.
Leertaste = Aufnahme starten/stoppen, ↑/↓ = Satz wählen, Enter = anhören.
Jede Aufnahme wird zu `daten/sprache/SPRnn.RAW` (8 Bit, 22222 Hz) und `SPRnn.LIP` (30 Mundformen pro Sekunde)
und sofort nach `dist/` und in die Dave Box kopiert. Fehlt eine Aufnahme, zeigt das Spiel nur den Text,
und der Mund bewegt sich nach den Buchstaben.

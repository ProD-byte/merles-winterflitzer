#!/bin/bash
# Baut MERLE.EXE (DJGPP, CWSDPMI eingebaut) nach dist/ und die PC-Vorschau werkzeug/pcshot.exe.
set -e
cd "$(dirname "$0")"
PY=${PY:-python}
$PY werkzeug/sprites.py
$PY werkzeug/texte.py
[ -f daten/MUSIK.RAW ] && [ src/gen_sfx.h -nt werkzeug/musik.py ] || $PY werkzeug/musik.py
[ -f daten/MUSIK11.RAW ] && [ daten/MUSIK11.RAW -nt werkzeug/stuecke.py ] || $PY werkzeug/stuecke.py
DJ=/d/Projekte/_werkzeuge/djgpp/djgpp
export PATH=$DJ/bin:$DJ/i586-pc-msdosdjgpp/bin:$PATH
mkdir -p dist
i586-pc-msdosdjgpp-gcc -O2 -march=i586 -ffast-math -Wall -Wno-unused-function \
    src/dosmain.c src/spiel.c -o dist/merle_raw.exe -lm
i586-pc-msdosdjgpp-strip dist/merle_raw.exe
(cd dist && exe2coff merle_raw.exe && cat /d/Projekte/_werkzeuge/cwsdpmi/bin/CWSDSTUB.EXE merle_raw > MERLE.EXE && rm -f merle_raw merle_raw.exe)
cp daten/MUSIK*.RAW dist/
mkdir -p daten/sprache; cp daten/sprache/SPR*.RAW daten/sprache/SPR*.LIP dist/ 2>/dev/null || true
PATH=/d/Projekte/_werkzeuge/msys64/ucrt64/bin:$PATH gcc -O2 -Wall -Wno-unused-function src/spiel.c src/pcshot.c -o werkzeug/pcshot.exe -lm
$PY werkzeug/schachtel.py
$PY -c "open('dist/LIESMICH.TXT','wb').write(open('werkzeug/liesmich.txt','rb').read().replace(b'\r',b'').replace(b'\n',b'\r\n'))"
(cd dist && rm -f MERLE.ZIP && $PY -c "import zipfile;z=zipfile.ZipFile('MERLE.ZIP','w',zipfile.ZIP_DEFLATED);[z.write(f,'MERLE/'+f) for f in ['MERLE.EXE','LIESMICH.TXT']+__import__('glob').glob('MUSIK*.RAW')+__import__('glob').glob('SPR*.*')+__import__('glob').glob('DAVEBOX/*')]")
ls -la dist

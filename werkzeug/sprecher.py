# Merles Winterflitzer – Sprecher-Fenster.
# Startet einen kleinen Server auf http://127.0.0.1:8777/ : alle Saetze der Geschichte,
# Aufnehmen im Browser, Anhoeren, Mundbewegung pruefen.
# Jede Aufnahme wird gespeichert (daten/sprache/SPRnn.WAV), fuer DOS umgewandelt
# (SPRnn.RAW: 8 Bit signed, 22222 Hz; SPRnn.LIP: 30 Mundbilder pro Sekunde)
# und sofort nach dist/ und in die Dave Box kopiert.
import io, json, os, shutil, sys, wave
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from urllib.parse import urlparse, parse_qs
import numpy as np

HIER = os.path.dirname(os.path.abspath(__file__))
WURZEL = os.path.dirname(HIER)
sys.path.insert(0, HIER)
from texte import SAETZE  # noqa: E402

SPRACHE = os.path.join(WURZEL, "daten", "sprache")
ZIELE = [os.path.join(WURZEL, "dist"),
         r"D:\Projekte\Raspberry Pi\davebox\dev\laufwerke\merle\MERLE"]
RATE = 22222
FPS = 30
os.makedirs(SPRACHE, exist_ok=True)


def wav_lesen(daten):
    with wave.open(io.BytesIO(daten)) as w:
        n, kan, breite, rate = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
        roh = w.readframes(n)
    if breite == 2:
        x = np.frombuffer(roh, dtype="<i2").astype(np.float32) / 32768
    elif breite == 1:
        x = (np.frombuffer(roh, dtype=np.uint8).astype(np.float32) - 128) / 128
    else:
        x = np.frombuffer(roh, dtype="<i4").astype(np.float32) / 2147483648
    if kan > 1:
        x = x.reshape(-1, kan).mean(axis=1)
    return x, rate


def mundformen(x):
    """30 Mundbilder pro Sekunde: 0 zu, 1 leicht offen, 2 A weit, 3 O/U rund, 4 E/I breit, 5 S/F/Sch mit Zaehnen.
    Lautstaerke -> wie weit offen; Verhaeltnis der Frequenzbaender -> welche Form.
    Die Grenzen passen sich an die Stimme an (Perzentile), damit es fuer jede Stimme klappt."""
    n = RATE // FPS
    fr = np.fft.rfftfreq(n, 1 / RATE)
    b1 = (fr >= 200) & (fr < 900)
    b2 = (fr >= 900) & (fr < 2600)
    b3 = (fr >= 3500)
    laut, q, zisch = [], [], []
    for i in range(0, len(x) - n + 1, n):
        f = x[i:i + n]
        sp = np.abs(np.fft.rfft(f * np.hanning(n))) ** 2
        e1, e2, e3 = sp[b1].sum(), sp[b2].sum(), sp[b3].sum()
        laut.append(float(np.sqrt(np.mean(f ** 2))))
        q.append(e2 / (e1 + e2 + 1e-9))
        zisch.append(e3 / (e1 + e2 + e3 + 1e-9))
    if not laut:
        return []
    laut, q, zisch = np.array(laut), np.array(q), np.array(zisch)
    oben = max(1e-4, float(np.percentile(laut, 95)))
    l = laut / oben
    stimmhaft = l > 0.18
    if stimmhaft.sum() >= 5:
        q_lo, q_hi = np.percentile(q[stimmhaft], [28, 72])
    else:
        q_lo, q_hi = 0.3, 0.6
    bilder = []
    for i in range(len(l)):
        if l[i] < 0.12:
            m = 0
        elif zisch[i] > 0.45:
            m = 5
        elif l[i] < 0.35:
            m = 1
        elif q[i] < q_lo:
            m = 3
        elif q[i] > q_hi:
            m = 4
        else:
            m = 2
        bilder.append(m)
    # glaetten: einzelne Ausreisser weg
    b = list(bilder)
    for i in range(1, len(b) - 1):
        if b[i - 1] == b[i + 1] != b[i]:
            b[i] = b[i - 1]
    # Mund nie laenger als 1 Bild direkt von weit offen auf zu: Zwischenbild einfuegen
    for i in range(1, len(b)):
        if b[i] == 0 and b[i - 1] in (2, 3, 4):
            b[i] = 1
    return b


FAKTOR = {"Knopf": 1.0, "Pino": 1.22, "Nordwind": 0.84, "Weihnachtsmann": 0.9, "Erzähler": 1.0}   # >1 hoeher, <1 tiefer
WER = {nr: wer for nr, wer, sz, t in SAETZE}


def umwandeln(nr, daten, veraendern):
    x, rate = wav_lesen(daten)
    # Rauschen am Anfang/Ende abschneiden
    pegel = np.abs(x)
    schwelle = max(0.01, float(pegel.max()) * 0.06)
    laut = np.where(pegel > schwelle)[0]
    if len(laut):
        a = max(0, laut[0] - int(0.08 * rate))
        e = min(len(x), laut[-1] + int(0.2 * rate))
        x = x[a:e]
    x = x - float(np.mean(x))
    # Pino hoeher, Nordwind tiefer (einfaches Umrechnen: Tonhoehe und Tempo zusammen)
    faktor = FAKTOR.get(WER.get(nr, "Knopf"), 1.0) if veraendern else 1.0
    ziel_n = int(len(x) * RATE / rate / faktor)
    if ziel_n < 10:
        raise ValueError("Aufnahme ist leer")
    y = np.interp(np.linspace(0, len(x) - 1, ziel_n), np.arange(len(x)), x)
    # leichte Glaettung gegen Aliasing, dann normalisieren und sanft begrenzen
    y = np.convolve(y, [0.25, 0.5, 0.25], mode="same")
    y = y / max(1e-4, float(np.abs(y).max())) * 0.95
    y = np.tanh(y * 1.4) / np.tanh(1.4)
    roh = np.clip(y * 120, -127, 127).astype(np.int8)
    lip = bytes(mundformen(y))
    name = f"SPR{nr:02d}"
    with open(os.path.join(SPRACHE, name + ".WAV"), "wb") as f:
        f.write(daten)
    roh.tofile(os.path.join(SPRACHE, name + ".RAW"))
    with open(os.path.join(SPRACHE, name + ".LIP"), "wb") as f:
        f.write(lip)
    for z in ZIELE:
        if os.path.isdir(z):
            shutil.copy(os.path.join(SPRACHE, name + ".RAW"), z)
            shutil.copy(os.path.join(SPRACHE, name + ".LIP"), z)
    return {"nr": nr, "dauer": round(len(roh) / RATE, 2), "lip": list(lip)}


def status():
    liste = []
    for nr, wer, sz, text in SAETZE:
        name = os.path.join(SPRACHE, f"SPR{nr:02d}")
        da = os.path.exists(name + ".RAW")
        dauer = round(os.path.getsize(name + ".RAW") / RATE, 2) if da else 0
        liste.append({"nr": nr, "wer": wer, "szene": sz, "text": text, "da": da, "dauer": dauer})
    return liste


SEITE = r"""<!DOCTYPE html>
<html lang="de"><head><meta charset="utf-8"><title>Sprecher-Fenster – Merles Winterflitzer</title>
<style>
 body{margin:0;font-family:Segoe UI,Arial,sans-serif;background:#0e1b33;color:#eef;}
 header{padding:14px 22px;background:#16294d;display:flex;align-items:center;gap:18px;border-bottom:3px solid #d0569a}
 h1{margin:0;font-size:22px} h1 b{color:#ff6fb0}
 .hilfe{font-size:13px;color:#aac}
 main{display:flex;gap:18px;padding:16px}
 #liste{flex:1;max-height:calc(100vh - 110px);overflow:auto}
 .zeile{display:flex;gap:10px;align-items:center;padding:8px 10px;margin:4px 0;border-radius:10px;background:#1a2c52;cursor:pointer}
 .zeile.aktiv{outline:3px solid #ffd84a;background:#223a6b}
 .nr{width:28px;text-align:right;color:#8af}
 .wer{width:124px;font-weight:bold} .Knopf{color:#e8f4ff} .Pino{color:#ffb347} .Nordwind{color:#9fd0ff} .Weihnachtsmann{color:#ff6b6b} .Erzähler{color:#f5d98b}
 #zaehler{font-size:15px;color:#ffd84a;margin-left:auto}
 .txt{flex:1;font-size:15px}
 .ok{width:70px;text-align:right;color:#7f7} .fehlt{color:#f88}
 #buehne{width:460px}
 #gross{font-size:26px;line-height:1.35;background:#fff;color:#123;border-radius:14px;padding:18px;min-height:150px}
 #gross .w{font-size:15px;color:#d0569a;font-weight:bold;display:block;margin-bottom:6px}
 .knoepfe{display:flex;gap:10px;margin:14px 0;flex-wrap:wrap}
 button{font-size:17px;padding:10px 16px;border-radius:10px;border:0;cursor:pointer;background:#2f5d8a;color:#fff}
 button.rot{background:#c0392b} button.rot.laeuft{background:#ff2020;animation:b 1s infinite}
 @keyframes b{50%{opacity:.6}}
 #pegel{height:12px;background:#223;border-radius:6px;overflow:hidden}#pegel div{height:100%;width:0;background:#4f4}
 canvas{background:#87b7ea;border-radius:14px;margin-top:12px;image-rendering:pixelated}
 #meldung{min-height:22px;color:#ffd84a;margin-top:8px}
 label{font-size:14px;color:#ccd}
</style></head><body>
<header><h1>Sprecher-Fenster · <b>Merles Winterflitzer</b></h1>
<div class="hilfe">Leertaste = Aufnahme starten/stoppen · ↑ ↓ = Satz wählen · Enter = anhören<br>
Jede Aufnahme kommt sofort ins Spiel (dist und Dave Box). Einfach nochmal aufnehmen, wenn's nicht passt.</div><div id="zaehler"></div></header>
<main><div id="liste"></div>
<div id="buehne">
 <div id="gross"></div>
 <div class="knoepfe">
  <button id="rec" class="rot">● Aufnehmen</button>
  <button id="hoer">▶ Anhören (wie im Spiel)</button>
  <button id="weiter">Nächster ↓</button>
 </div>
 <div id="pegel"><div></div></div>
 <label><input type="checkbox" id="hoch" checked> Stimmen verändern: Pino etwas höher, Nordwind und Weihnachtsmann etwas tiefer</label>
 <div><label><input type="checkbox" id="nurfehlt"> nur Sätze zeigen, die noch fehlen</label></div>
 <div id="meldung"></div>
 <canvas id="mund" width="200" height="150" style="width:400px;height:300px"></canvas>
</div></main>
<script>
let saetze=[], wahl=0, ctx=null, quelle=null, proz=null, puffer=[], laeuft=false, strom=null, lips={};
const $=s=>document.querySelector(s);
async function laden(){ saetze=await (await fetch('/status')).json(); zeigen(); }
function zeigen(){
  const fehlt=saetze.filter(s=>!s.da).length;
  $('#zaehler').textContent=fehlt?`Noch ${fehlt} von ${saetze.length} Sätzen aufnehmen`:'Alle Sätze aufgenommen ✓';
  const nur=$('#nurfehlt').checked;
  $('#liste').innerHTML=saetze.map((s,i)=>(nur&&s.da&&i!=wahl)?'':`<div class="zeile ${i==wahl?'aktiv':''}" onclick="waehle(${i})">
   <span class="nr">${s.nr}</span><span class="wer ${s.wer}">${s.wer}</span><span class="txt">${s.text}</span>
   <span class="ok ${s.da?'':'fehlt'}">${s.da?('✓ '+s.dauer+' s'):'fehlt'}</span></div>`).join('');
  const s=saetze[wahl]; if(!s) return;
  $('#gross').innerHTML=`<span class="w">${s.wer} sagt (${s.szene}):</span>${s.text}`;
  document.querySelector('.zeile.aktiv')?.scrollIntoView({block:'nearest'});
  zeichne(0,0);
}
function waehle(i){ if(laeuft) return; wahl=i; zeigen(); }
async function start(){
  if(!strom){ strom=await navigator.mediaDevices.getUserMedia({audio:{echoCancellation:false,noiseSuppression:true,autoGainControl:false}}); }
  ctx=ctx||new AudioContext(); await ctx.resume();
  quelle=ctx.createMediaStreamSource(strom); proz=ctx.createScriptProcessor(4096,1,1); puffer=[];
  proz.onaudioprocess=e=>{ const d=e.inputBuffer.getChannelData(0); puffer.push(new Float32Array(d));
     let m=0; for(const v of d) m=Math.max(m,Math.abs(v)); $('#pegel div').style.width=Math.min(100,m*130)+'%'; };
  quelle.connect(proz); proz.connect(ctx.destination); laeuft=true;
  $('#rec').textContent='■ Stopp'; $('#rec').classList.add('laeuft'); $('#meldung').textContent='Aufnahme läuft … sprich jetzt!';
}
function wav(daten,rate){
  let n=daten.reduce((a,b)=>a+b.length,0), buf=new ArrayBuffer(44+n*2), v=new DataView(buf), o=44;
  const s=(p,t)=>{for(let i=0;i<t.length;i++)v.setUint8(p+i,t.charCodeAt(i))};
  s(0,'RIFF');v.setUint32(4,36+n*2,true);s(8,'WAVE');s(12,'fmt ');v.setUint32(16,16,true);v.setUint16(20,1,true);v.setUint16(22,1,true);
  v.setUint32(24,rate,true);v.setUint32(28,rate*2,true);v.setUint16(32,2,true);v.setUint16(34,16,true);s(36,'data');v.setUint32(40,n*2,true);
  for(const d of daten) for(const x of d){ v.setInt16(o,Math.max(-1,Math.min(1,x))*32767,true); o+=2; }
  return new Blob([buf],{type:'audio/wav'});
}
async function stopp(){
  laeuft=false; quelle.disconnect(); proz.disconnect(); $('#pegel div').style.width='0';
  $('#rec').textContent='● Aufnehmen'; $('#rec').classList.remove('laeuft');
  const s=saetze[wahl]; $('#meldung').textContent='Wird umgewandelt …';
  const hoch=$('#hoch').checked?1:0;
  const r=await fetch(`/speichern?nr=${s.nr}&hoch=${hoch}`,{method:'POST',body:wav(puffer,ctx.sampleRate)});
  const j=await r.json();
  if(j.fehler){ $('#meldung').textContent='Fehler: '+j.fehler; return; }
  lips[s.nr]=j.lip; $('#meldung').textContent=`Gespeichert: ${j.dauer} s – ist schon im Spiel. Mit Enter anhören.`;
  await laden(); anhoeren();
}
async function anhoeren(){
  const s=saetze[wahl]; if(!s||!s.da){ $('#meldung').textContent='Für diesen Satz gibt es noch keine Aufnahme.'; return; }
  if(!lips[s.nr]) lips[s.nr]=await (await fetch('/lip?nr='+s.nr)).json();
  const a=new Audio('/spiel.wav?nr='+s.nr+'&t='+Date.now()); const lip=lips[s.nr];
  a.play(); const schritt=()=>{ if(a.paused||a.ended){zeichne(0,0);return;} zeichne(lip[Math.floor(a.currentTime*30)]||0, a.currentTime); requestAnimationFrame(schritt); };
  requestAnimationFrame(schritt);
}
function zeichne(m,t){  // kleine Vorschau: Knopfs Kopf mit Mundform
  const c=$('#mund').getContext('2d'); c.fillStyle='#87b7ea'; c.fillRect(0,0,200,150);
  const pino=saetze[wahl]&&saetze[wahl].wer=='Pino', wind=saetze[wahl]&&saetze[wahl].wer=='Nordwind';
  if(wind){ c.fillStyle='#dde8f4'; [[60,85,38],[100,70,48],[145,85,38],[100,100,40]].forEach(k=>{c.beginPath();c.arc(k[0],k[1],k[2],0,7);c.fill();});
    c.fillStyle='#223'; c.fillRect(78,62,9,12); c.fillRect(113,62,9,12); c.fillRect(74,54,16,3); c.fillRect(110,54,16,3);
    const f=[[16,3],[14,7],[16,16],[9,12],[20,7],[16,5]][m]; c.fillStyle='#3a0d12'; c.beginPath(); c.ellipse(100,96,f[0]/1.2,f[1]/1.2,0,0,7);
    if(m==0){ c.fillRect(86,95,28,3); } else c.fill(); return; }
  c.fillStyle=pino?'#203040':'#fff'; c.beginPath(); c.arc(100,80,55,0,7); c.fill();
  if(!pino){ c.fillStyle='#111'; c.fillRect(60,8,80,22); c.fillRect(48,28,104,7); }
  c.fillStyle=pino?'#fff':'#111'; c.beginPath(); c.arc(80,65,6,0,7); c.arc(120,65,6,0,7); c.fill();
  if(pino){ c.fillStyle='#ffb347'; const o=[0,4,10,7,5,3][m]; c.fillRect(85,82,30,6); c.fillRect(85,88+o,30,6); return; }
  c.fillStyle='#ff8c1a'; c.beginPath(); c.moveTo(100,76); c.lineTo(130,82); c.lineTo(100,86); c.fill();
  c.fillStyle='#3a0d12'; c.strokeStyle='#111'; c.lineWidth=3;
  const f=[[24,3],[20,9],[22,22],[12,16],[30,10],[26,7]][m]; c.beginPath(); c.ellipse(100,110,f[0]/1.2,f[1]/1.2,0,0,7);
  if(m==0){ c.moveTo(80,110); c.lineTo(120,110); c.stroke(); } else { c.fill(); c.stroke(); }
  if(m==4||m==5){ c.fillStyle='#fff'; c.fillRect(100-f[0]/1.3,104,f[0]*1.5,4); }
}
$('#rec').onclick=()=>laeuft?stopp():start(); $('#hoer').onclick=anhoeren;
function naechster(){ let i=wahl+1; if($('#nurfehlt').checked) while(i<saetze.length&&saetze[i].da) i++; waehle(Math.min(saetze.length-1,i)); }
$('#weiter').onclick=naechster; $('#nurfehlt').onchange=zeigen;
document.onkeydown=e=>{ if(e.code=='Space'){e.preventDefault(); laeuft?stopp():start();}
  else if(e.code=='ArrowDown'){e.preventDefault(); naechster();}
  else if(e.code=='ArrowUp'){e.preventDefault(); waehle(Math.max(0,wahl-1));}
  else if(e.code=='Enter'){e.preventDefault(); anhoeren();} };
laden();
</script></body></html>"""


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def senden(self, code, daten, typ):
        self.send_response(code)
        self.send_header("Content-Type", typ)
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(daten)

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        if u.path == "/":
            self.senden(200, SEITE.encode("utf-8"), "text/html; charset=utf-8")
        elif u.path == "/status":
            self.senden(200, json.dumps(status()).encode(), "application/json")
        elif u.path == "/lip":
            p = os.path.join(SPRACHE, f"SPR{int(q['nr']):02d}.LIP")
            self.senden(200, json.dumps(list(open(p, "rb").read()) if os.path.exists(p) else []).encode(), "application/json")
        elif u.path == "/spiel.wav":
            p = os.path.join(SPRACHE, f"SPR{int(q['nr']):02d}.RAW")
            if not os.path.exists(p):
                return self.senden(404, b"", "text/plain")
            x = np.fromfile(p, dtype=np.int8).astype(np.int16) + 128
            b = io.BytesIO()
            with wave.open(b, "wb") as w:
                w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE); w.writeframes(x.astype(np.uint8).tobytes())
            self.senden(200, b.getvalue(), "audio/wav")
        else:
            self.senden(404, b"", "text/plain")

    def do_POST(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        if u.path != "/speichern":
            return self.senden(404, b"", "text/plain")
        daten = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        try:
            erg = umwandeln(int(q["nr"]), daten, q.get("hoch") == "1")
        except Exception as e:
            erg = {"fehler": str(e)}
        self.senden(200, json.dumps(erg).encode(), "application/json")


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--neu":
        # alle vorhandenen WAV-Aufnahmen neu umwandeln (z. B. nach Aenderungen am Umwandeln)
        for nr, wer, sz, t in SAETZE:
            p = os.path.join(SPRACHE, f"SPR{nr:02d}.WAV")
            if os.path.exists(p):
                print(umwandeln(nr, open(p, "rb").read(), True)["dauer"], p)
        sys.exit(0)
    port = 8777
    print(f"Sprecher-Fenster: http://127.0.0.1:{port}/", flush=True)
    ThreadingHTTPServer(("127.0.0.1", port), Handler).serve_forever()

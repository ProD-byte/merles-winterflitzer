/* Merles Winterflitzer – das Spiel (plattformunabhaengig).
   Merle flitzt auf Schlittschuhen und mit dem Schlitten durch drei Winterstrecken,
   springt ueber Hindernisse, duckt sich unter Leinen und Aesten durch und sammelt Sterne.
   Am Ende wartet die Schatzrunde mit drei Truhen. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "spiel.h"
#include "gen_font.h"
#include "gen_sprites.h"
#include "gen_sfx.h"
#include "gen_texte.h"

/* Sinus aus der Tabelle: die FPU-Emulation in DOSBox ist langsam */
static float sintab[1024];
static float fsin(float x)
{
    int i = (int)(x * (1024.0f / 6.2831853f));
    return sintab[i & 1023];
}
#define sinf(x) fsin(x)
#define cosf(x) fsin((x) + 1.5707963f)

unsigned char fb[W * H];
unsigned char pal[768];
int spiel_auto = 0;
int spiel_zustand_nr = 0;
int spiel_strecke_nr = 0;
int spiel_treffer = 0, spiel_treffer_typ = -1;
float spiel_treffer_x;

/* ---------- Zufall ---------- */
static unsigned long zz = 12345;
static int zuf(int n) { zz = zz * 1103515245UL + 12345UL; return (int)((zz >> 8) % (unsigned long)n); }
static float zuff(void) { return zuf(10000) / 10000.0f; }

/* ---------- Palette ---------- */
#define P_HIMMEL 64      /* 64 Stufen Himmelsverlauf */
#define P_LICHT 128      /* 32 Stufen Polarlicht */
#define P_SEE 160        /* 16 Stufen Eis/See */

static void farbe(int i, int r, int g, int b) { pal[i * 3] = r; pal[i * 3 + 1] = g; pal[i * 3 + 2] = b; }
static void verlauf(int i0, int n, int r0, int g0, int b0, int r1, int g1, int b1)
{
    int i;
    for (i = 0; i < n; i++) {
        float t = n > 1 ? (float)i / (n - 1) : 0;
        farbe(i0 + i, (int)(r0 + (r1 - r0) * t), (int)(g0 + (g1 - g0) * t), (int)(b0 + (b1 - b0) * t));
    }
}

/* ---------- Zeichnen ---------- */
static void px(int x, int y, int c) { if ((unsigned)x < W && (unsigned)y < H) fb[y * W + x] = c; }
static void rechteck(int x, int y, int w, int h, int c)
{
    int i, j;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > W) w = W - x;
    if (y + h > H) h = H - y;
    if (w <= 0 || h <= 0) return;
    for (j = y; j < y + h; j++) memset(fb + j * W + x, c, w);
    (void)i;
}
static void vlinie(int x, int y0, int y1, int c) { int y; if (y0 > y1) { y = y0; y0 = y1; y1 = y; } for (y = y0; y <= y1; y++) px(x, y, c); }
static void linie(int x0, int y0, int x1, int y1, int c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int e2 = 2 * e;
        px(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void kreis(int cx, int cy, int r, int c)
{
    int x, y;
    for (y = -r; y <= r; y++)
        for (x = -r; x <= r; x++)
            if (x * x + y * y <= r * r + r) px(cx + x, cy + y, c);
}
static void bild(const Bild *b, int x, int y)
{
    int i, j;
    for (j = 0; j < b->h; j++) {
        int yy = y + j;
        if ((unsigned)yy >= H) continue;
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + i];
            if (v && (unsigned)(x + i) < W) fb[yy * W + x + i] = v - 1;
        }
    }
}
static void bild_gross(const Bild *b, int x, int y, int s)
{
    int i, j;
    for (j = 0; j < b->h; j++)
        for (i = 0; i < b->w; i++) {
            int v = b->p[j * b->w + i];
            if (v) rechteck(x + i * s, y + j * s, s, s, v - 1);
        }
}
static void bild_farbe(const Bild *b, int x, int y, int c)   /* Silhouette in einer Farbe */
{
    int i, j;
    for (j = 0; j < b->h; j++)
        for (i = 0; i < b->w; i++)
            if (b->p[j * b->w + i]) px(x + i, y + j, c);
}

/* ---------- Schrift (VGA 8x16, Codepage 437) ---------- */
static int zeichen(const char **s)
{
    unsigned char c = (unsigned char)**s;
    unsigned u;
    (*s)++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0) { u = ((c & 0x1F) << 6) | ((unsigned char)**s & 0x3F); (*s)++; }
    else if ((c & 0xF0) == 0xE0) {
        u = ((c & 0x0F) << 12) | (((unsigned char)(*s)[0] & 0x3F) << 6) | ((unsigned char)(*s)[1] & 0x3F);
        (*s) += 2;
    } else return '?';
    switch (u) {
    case 0xE4: return 0x84; case 0xF6: return 0x94; case 0xFC: return 0x81;
    case 0xC4: return 0x8E; case 0xD6: return 0x99; case 0xDC: return 0x9A; case 0xDF: return 0xE1;
    case 0x2191: return 0x18; case 0x2193: return 0x19; case 0x2192: return 0x1A; case 0x2190: return 0x1B;
    case 0x2665: return 3; case 0x263A: return 1; case 0x266A: return 13;
    }
    return '?';
}
static int textbreite(const char *s, int sk) { int n = 0; while (*s) { zeichen(&s); n++; } return n * 8 * sk; }
static void text_roh(int x, int y, const char *s, int c, int sk)
{
    while (*s) {
        int ch = zeichen(&s), r, b;
        for (r = 0; r < 16; r++) {
            int bits = font16[ch * 16 + r];
            for (b = 0; b < 8; b++)
                if (bits & (0x80 >> b)) {
                    if (sk == 1) px(x + b, y + r, c);
                    else rechteck(x + b * sk, y + r * sk, sk, sk, c);
                }
        }
        x += 8 * sk;
    }
}
static void text(int x, int y, const char *s, int c, int sk)
{
    int d;
    for (d = 1; d <= sk; d++) text_roh(x + d, y + d, s, F_LINIE, sk);
    text_roh(x - 1, y, s, F_LINIE, sk); text_roh(x, y - 1, s, F_LINIE, sk);
    text_roh(x, y, s, c, sk);
}
static void text_mitte(int y, const char *s, int c, int sk) { text((W - textbreite(s, sk)) / 2, y, s, c, sk); }

/* ---------- Teilchen (Glitzer, Schneespritzer, Konfetti) ---------- */
#define TN 160
typedef struct { float x, y, vx, vy; int c, leben, art; } Teilchen;
static Teilchen tl[TN];
static void teilchen(float x, float y, float vx, float vy, int c, int leben, int art)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben <= 0) {
            tl[i].x = x; tl[i].y = y; tl[i].vx = vx; tl[i].vy = vy; tl[i].c = c; tl[i].leben = leben; tl[i].art = art;
            return;
        }
}
static void teilchen_tick(void)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben > 0) {
            tl[i].leben--;
            tl[i].x += tl[i].vx; tl[i].y += tl[i].vy;
            tl[i].vy += tl[i].art == 1 ? 0.04f : 0.12f;
        }
}
static void teilchen_zeichnen(void)
{
    int i;
    for (i = 0; i < TN; i++)
        if (tl[i].leben > 0) {
            int x = (int)tl[i].x, y = (int)tl[i].y;
            if (tl[i].art == 2) { px(x, y, tl[i].c); px(x + 1, y, tl[i].c); px(x, y + 1, tl[i].c); px(x + 1, y + 1, tl[i].c); }
            else if (tl[i].art == 3 && tl[i].leben > 4) { px(x, y, tl[i].c); px(x - 1, y, tl[i].c); px(x + 1, y, tl[i].c); px(x, y - 1, tl[i].c); px(x, y + 1, tl[i].c); }
            else px(x, y, tl[i].c);
        }
}
static void glitzer(int x, int y, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        float a = zuff() * 6.283f, v = 0.6f + zuff() * 1.6f;
        teilchen(x, y, cosf(a) * v, sinf(a) * v - 0.8f, zuf(2) ? F_GELB : F_WEISS, 20 + zuf(15), 3);
    }
}
static void konfetti(int n)
{
    static const int cs[] = {F_GELB, F_JACKEP, F_TUERKIS, F_GRUEN, F_ORANGE, F_WEISS, F_LILA};
    int i;
    for (i = 0; i < n; i++)
        teilchen(zuf(W), -zuf(40), (zuff() - 0.5f) * 0.8f, 0.3f + zuff(), cs[zuf(7)], 160 + zuf(80), 2);
}

/* ---------- Schneeflocken ---------- */
#define SF 70
static float flx[SF], fly[SF], flv[SF];
static void flocken_init(void) { int i; for (i = 0; i < SF; i++) { flx[i] = zuf(W); fly[i] = zuf(H); flv[i] = 0.3f + zuff() * 0.8f; } }
static void flocken(float wind, int c1, int c2)
{
    int i;
    for (i = 0; i < SF; i++) {
        fly[i] += flv[i]; flx[i] -= wind * flv[i] + sinf(fly[i] * 0.05f + i) * 0.2f;
        if (fly[i] > H) { fly[i] = -2; flx[i] = zuf(W + 60); }
        if (flx[i] < -2) flx[i] += W + 4;
        if (flx[i] > W + 2) flx[i] -= W + 4;
        px((int)flx[i], (int)fly[i], flv[i] > 0.8f ? c1 : c2);
        if (flv[i] > 0.9f) px((int)flx[i] + 1, (int)fly[i], c1);
    }
}

/* ================= Spielwelt ================= */
enum { Z_TITEL, Z_INTRO, Z_SPIEL, Z_PAUSE, Z_GESCHAFFT, Z_SCHADE, Z_SCHATZ, Z_ENDE, Z_RAETSEL, Z_GESCHICHTE, Z_NAME, Z_BESTE };
enum { H_BROCKEN, H_HAUFEN, H_STUMPF, H_SCHNEEMANN, H_LEINE, H_AST, H_ZAPFEN, I_STERN, I_HERZ };
#define MAXD 400
typedef struct { int typ; float x; int hoch; int weg; } Ding;

#define STRECKEN 7
static const char *const STRECKE_NAME[STRECKEN] = {"Der Eissee", "Der Winterwald", "Die Kristallhöhle", "Die große Abfahrt",
                                                   "Die Bobbahn", "Polarlicht-Nacht", "Nordwind-Jagd"};
static const int ART3D[STRECKEN] = {1, 0, 1, 1, 1, 0, 1};     /* 1 = Pseudo-3D von hinten, 0 = Seitenansicht */
/* 0 Eissee/Tag, 1 Wald/Abend, 2 Nacht, 3 Abfahrt/Tag, 4 Kristallhoehle, 5 Bobbahn/Abendrot, 6 Nordwind-Nacht */
static const int LOOK[STRECKEN] = {0, 1, 4, 3, 5, 2, 6};
static int erreicht;            /* bis zu welcher Strecke Merle schon gekommen ist (gespeichert) */
static float licht_staerke = 1.0f;   /* Polarlicht: 0 = aus (Sterne weg), 1 = voll */
static void licht_farben(void);
static void polarlicht(void);
static void nordwind_zeichnen(int cx, int cy, int r, int mund, int laune, int blasen);
static void fkreis(int cx, int cy, int r, int c);
static int szene_vor_strecke(int n);
static int turbo;
static void kristall(int cx, int by, int hw, int h, int c1, int c2, int clip);
static const char *const STUFE_NAME[3] = {"Leicht", "Mittel", "Schwer"};
static const float STUFE_TEMPO[3] = {1.55f, 2.05f, 2.6f};
static const int STUFE_HERZEN[3] = {5, 4, 3};
static const int STUFE_ABSTAND[3] = {240, 175, 135};
#define LAENGE 4600
#define MX 70               /* Merles Bildschirmposition */

/* eingebundene Teile (fahrt3d.c, raetsel.c) */
static void fahrt_start(void);
static void fahrt_logik(const Eingabe *e);
static float fahrt_fortschritt(void);
static void welt3(int mit_merle);
static void raetsel_start(int art);
static int raetsel_tick(const Eingabe *e);
static void raetsel_zeichnen(void);
static void raetsel_auto(Eingabe *e);
enum { NACH_INTRO, NACH_SCHATZ, NACH_ENDE, NACH_SCHATZ_KETTE };
static void geschichte_start(int szene, int nach);
static void geschichte_kette(int szene, int folge, int nach);
static void geschichte_kette3(int szene, int folge, int folge2, int nach);
static void ruf_reset(void);
static void beste_laden(void);
static int beste_platz(int s);
static void beste_eintragen(const char *name, int s, int st);
static void name_start(void);
static int name_tick(const Eingabe *e, int ok_neu);
static void name_zeichnen(void);
static void beste_zeichnen(void);
static char name_ein[20];
static int beste_neu;
static void ruf_regie(void);
static void ruf_tick(void);
static void ruf_zeichnen(void);
static void pino_buehne(int x, int gy, int redet, int mund);
static int geschichte_tick(const Eingabe *e);
static void geschichte_zeichnen(void);
static void geschichte_auto(Eingabe *e);
static void schatz_start(void);
static void paletten_strecke(int s);
static void licht_tabellen(void);
static void zusatzfarben(void);
static const char *hinweis3;
static int tore, tore_max, tor_text;
static float pos3, spx, kamx, tempo3;

static int zustand, ztimer, stufe = 0, strecke, menu_wahl, look, huegelig;
static Ding dinge[MAXD];
static int nd;
static float kam, tempo, py, vy;
static int am_boden, duckt, herzen, sterne, sterne_start, unverw, autsch, rekord, neuer_rekord;
static int hinweis_hoch, hinweis_runter, hinweis_zeit, hinweis_art;
static int truhe_wahl, truhe_offen, truhe_inhalt[3], truhe_bonus;
static long tick_nr;
static Eingabe alt;
static int zuletzt_bremse;

static int gedrueckt(int jetzt, int vorher) { return jetzt && !vorher; }

static void rekord_laden(void)
{
    FILE *f = fopen("MERLE.DAT", "rb");
    rekord = 0; erreicht = 0;
    if (f) {
        if (fread(&rekord, sizeof rekord, 1, f) != 1) rekord = 0;
        if (fread(&erreicht, sizeof erreicht, 1, f) != 1) erreicht = 0;
        fclose(f);
    }
    if (rekord < 0 || rekord > 99999) rekord = 0;
    if (erreicht < 0 || erreicht >= STRECKEN) erreicht = 0;
}
static void rekord_speichern(void)
{
    FILE *f = fopen("MERLE.DAT", "wb");
    if (f) { fwrite(&rekord, sizeof rekord, 1, f); fwrite(&erreicht, sizeof erreicht, 1, f); fclose(f); }
}

/* Bodenhoehe (Fuesse) an Weltposition x */
static int boden(float x)
{
    if (huegelig)
        return 152 + (int)(9 * sinf(x * 0.0105f) + 6 * sinf(x * 0.027f + 1.0f));
    return 160;
}

/* Hindernis-Masse: Breite, Hoehe (Bodenhindernis) bzw. Unterkante (ueber Kopf) */
static int ding_breite(int t)
{
    switch (t) {
    case H_BROCKEN: return 16; case H_HAUFEN: return 22; case H_STUMPF: return 14; case H_SCHNEEMANN: return 16;
    case H_LEINE: return 44; case H_AST: return 46; case H_ZAPFEN: return 40;
    default: return 10;
    }
}
static int ding_hoehe(int t)
{
    switch (t) {
    case H_BROCKEN: return 10; case H_HAUFEN: return 8; case H_STUMPF: return 11; case H_SCHNEEMANN: return 22;
    default: return 0;
    }
}
static int ueberkopf(int t) { return t == H_LEINE || t == H_AST || t == H_ZAPFEN; }
#define KOPF_FREI 23        /* Unterkante der Ueber-Kopf-Hindernisse ueber dem Boden */

static void dazu(int typ, float x, int hoch) { if (nd < MAXD) { dinge[nd].typ = typ; dinge[nd].x = x; dinge[nd].hoch = hoch; dinge[nd].weg = 0; nd++; } }

static void strecke_bauen(void)
{
    static const int boden_typen[3][3] = {{H_BROCKEN, H_HAUFEN, H_BROCKEN}, {H_STUMPF, H_HAUFEN, H_STUMPF}, {H_SCHNEEMANN, H_BROCKEN, H_HAUFEN}};
    static const int kopf_typ[3] = {H_LEINE, H_AST, H_ZAPFEN};
    float x = 420;
    int n = 0, herz_gesetzt = 0, i;
    zz = 777 + look * 131 + stufe * 17;
    nd = 0;
    while (x < LAENGE - 250) {
        int art = zuf(10), typ;
        float abst = STUFE_ABSTAND[stufe] * (1.0f + zuff() * 0.7f) * (1.0f + 0.05f * strecke);
        /* zuerst zwei leichte Bodenhindernisse, dann das erste Ducken */
        if (n < 2) art = 0;
        else if (n == 2) art = 6;
        if (art < 5) {
            typ = boden_typen[look][zuf(3)];
            if (stufe == 0 && typ == H_SCHNEEMANN && zuf(2)) typ = H_BROCKEN;
            dazu(typ, x, 0);
            /* Sternenbogen ueber dem Hindernis */
            for (i = -2; i <= 2; i++) dazu(I_STERN, x + ding_breite(typ) / 2 - 5 + i * 13, 26 + 14 - abs(i) * 6 + ding_hoehe(typ) / 2);
        } else if (art < 8) {
            typ = kopf_typ[look];
            dazu(typ, x, 0);
            for (i = 0; i < 3; i++) dazu(I_STERN, x + 6 + i * 13, 4);    /* tief: nur beim Ducken */
        } else {
            /* Sternenreihe und eine kleine Pause */
            for (i = 0; i < 5; i++) dazu(I_STERN, x + i * 16, 8);
            if (stufe > 0) dazu(boden_typen[look][zuf(3)], x + 5 * 16 + 70, 0);
        }
        if (!herz_gesetzt && x > LAENGE / 2) { dazu(I_HERZ, x + abst * 0.5f, 34); herz_gesetzt = 1; }
        x += abst;
        n++;
    }
}

static void strecke_start(void)
{
    look = LOOK[strecke]; huegelig = (look == 1);
    if (strecke > erreicht) { erreicht = strecke; rekord_speichern(); }
    paletten_strecke(look);
    spiel_strecke_nr = strecke;
    herzen = STUFE_HERZEN[stufe];
    sterne_start = sterne;
    unverw = 0; autsch = 0;
    if (ART3D[strecke]) { fahrt_start(); return; }
    kam = 0; tempo = 0.5f; vy = 0; am_boden = 1; duckt = 0; unverw = 0; autsch = 0;
    py = boden(kam + MX);
    herzen = STUFE_HERZEN[stufe];
    sterne_start = sterne;
    ruf_reset();
    hinweis_zeit = 0;
    strecke_bauen();
    spiel_strecke_nr = strecke;
}

static void paletten_strecke(int s)
{
    if (s == 0) {
        verlauf(P_HIMMEL, 64, 18, 34, 58, 54, 60, 63);
        verlauf(P_SEE, 16, 46, 58, 63, 24, 40, 54);
    } else if (s == 1) {
        verlauf(P_HIMMEL, 40, 22, 16, 40, 63, 36, 34);
        verlauf(P_HIMMEL + 40, 24, 63, 36, 34, 63, 52, 30);
        verlauf(P_SEE, 16, 63, 63, 63, 44, 44, 56);
    } else if (s == 3) {
        verlauf(P_HIMMEL, 64, 14, 30, 58, 46, 56, 63);
        verlauf(P_SEE, 16, 63, 63, 63, 44, 48, 58);
    } else if (s == 4) {      /* Kristallhoehle */
        verlauf(P_HIMMEL, 32, 4, 3, 12, 12, 8, 26);
        verlauf(P_HIMMEL + 32, 32, 12, 8, 26, 20, 14, 40);
        verlauf(P_SEE, 16, 30, 50, 60, 4, 8, 20);
        verlauf(P_LICHT, 32, 12, 8, 26, 50, 63, 63);
    } else if (s == 5) {      /* Bobbahn im Abendrot */
        verlauf(P_HIMMEL, 32, 16, 10, 40, 50, 20, 44);
        verlauf(P_HIMMEL + 32, 32, 50, 20, 44, 63, 44, 24);
        verlauf(P_SEE, 16, 54, 62, 63, 34, 48, 60);
    } else {
        verlauf(P_HIMMEL, 64, 1, 2, 8, 8, 12, 30);
        verlauf(P_SEE, 16, 10, 18, 36, 3, 6, 16);
    }
    licht_tabellen();
}

void spiel_init(void)
{
    int k;
    for (k = 0; k < 1024; k++) sintab[k] = (float)sin(k * 6.2831853 / 1024);
    memset(pal, 0, sizeof pal);
    {
        int i;
        for (i = 0; i < F_ANZAHL; i++) farbe(i, feste_farben[i * 3], feste_farben[i * 3 + 1], feste_farben[i * 3 + 2]);
    }
    zusatzfarben();
    paletten_strecke(0);
    rekord_laden();
    beste_laden();
    flocken_init();
    zustand = Z_TITEL; ztimer = 0; menu_wahl = erreicht > 0 ? 1 : 0;
    strecke = 0; kam = 0;
    musik_lautstaerke(100);
}

/* ---------- Kollision ---------- */
static int merle_kasten(int *x0, int *y0, int *x1, int *y1)
{
    int gy = (int)py;
    *x0 = (int)kam + MX + 4; *x1 = (int)kam + MX + 15;
    *y1 = gy - 2;
    *y0 = gy - (duckt ? 17 : 27);
    return 0;
}
static int beruehrt(Ding *d)
{
    int mx0, my0, mx1, my1, x0, x1, y0, y1, gy = boden(d->x);
    merle_kasten(&mx0, &my0, &mx1, &my1);
    if (d->typ == I_STERN || d->typ == I_HERZ) {
        x0 = (int)d->x - 2; x1 = (int)d->x + 11;
        y1 = gy - d->hoch + 2; y0 = y1 - 13;
    } else if (ueberkopf(d->typ)) {
        x0 = (int)d->x + 4; x1 = (int)d->x + ding_breite(d->typ) - 4;
        y0 = 0; y1 = boden(kam + MX + 8) - KOPF_FREI;   /* Luecke immer ueber Merles Boden */
    } else {
        x0 = (int)d->x + 3; x1 = (int)d->x + ding_breite(d->typ) - 3;
        y0 = gy - ding_hoehe(d->typ) + 2; y1 = gy;
    }
    return mx1 > x0 && mx0 < x1 && my1 > y0 && my0 < y1;
}

/* ---------- Autopilot fuer Tests ---------- */
static void autopilot3(Eingabe *e);
static void autopilot(Eingabe *e)
{
    int i;
    memset(e, 0, sizeof *e);
    if (zustand == Z_RAETSEL) { raetsel_auto(e); return; }
    if (zustand == Z_GESCHICHTE) { geschichte_auto(e); return; }
    if (zustand == Z_SPIEL && ART3D[strecke]) { autopilot3(e); return; }
    if (zustand == Z_SPIEL) {
        float mx = kam + MX + 15;
        for (i = 0; i < nd; i++) {
            Ding *d = &dinge[i];
            float dist = d->x - mx;
            if (d->typ >= I_STERN || d->x + ding_breite(d->typ) < kam + MX) continue;
            if (ueberkopf(d->typ)) { if (dist < 30) e->runter = 1; }
            else if (dist < 17 * tempo - ding_breite(d->typ) / 2 + 6 && dist > 0) e->hoch = 1;
            break;
        }
        if ((tick_nr / 300) % 3 == 1) e->rechts = 1;
    } else if (zustand == Z_SCHATZ) {
        if (ztimer == 40) e->rechts = 1;
        if (ztimer == 70) e->ok = 1;
        if (ztimer > 260 && ztimer % 20 == 0) e->ok = 1;
    } else if (zustand == Z_TITEL) {
        if (ztimer == 120) e->ok = 1;
    } else {
        if (ztimer > 120 && ztimer % 30 == 0) e->ok = 1;
    }
}

/* ---------- Ablauf ---------- */
static void wechsel(int z) { zustand = z; ztimer = 0; spiel_zustand_nr = z; }

static void spiel_logik(const Eingabe *e)
{
    int i, ziel_x = LAENGE;
    float soll = STUFE_TEMPO[stufe] * (1.0f + 0.08f * strecke);
    if (e->rechts) soll += 1.1f;
    if (e->links) soll -= 0.8f;
    if (soll < 0.7f) soll = 0.7f;
    if (e->links && !zuletzt_bremse && am_boden) ton(T_BREMS);
    zuletzt_bremse = e->links;
    tempo += (soll - tempo) * (soll > tempo ? 0.03f : 0.06f);
    if (autsch > 0) { autsch--; tempo *= 0.97f; }
    kam += tempo;

    /* Springen / Ducken */
    {
        int gy = boden(kam + MX + 8);
        if (am_boden) {
            py = gy;
            duckt = e->runter;
            if ((gedrueckt(e->hoch, alt.hoch) || gedrueckt(e->ok, alt.ok)) && !duckt) {
                vy = -4.4f; am_boden = 0; ton(T_SPRUNG);
                for (i = 0; i < 5; i++) teilchen(MX + 8, py, -zuff() * 1.5f, -zuff() * 1.2f, F_WEISS, 15, 0);
            }
        } else {
            duckt = 0;
            vy += e->runter ? 0.42f : 0.25f;
            py += vy;
            if (py >= gy) { py = gy; vy = 0; am_boden = 1; }
        }
        /* Schnee-/Eisspritzer an den Kufen */
        if (am_boden && tick_nr % 3 == 0)
            teilchen(MX + 3 + zuf(4), py - 1, -tempo * 0.6f - zuff(), -zuff() * 0.8f, look == 2 ? F_EIS1 : F_WEISS, 10 + zuf(8), 0);
    }

    /* Dinge */
    for (i = 0; i < nd; i++) {
        Ding *d = &dinge[i];
        if (d->weg || d->x > kam + W + 20 || d->x + 60 < kam) continue;
        if (!beruehrt(d)) continue;
        if (d->typ == I_STERN) {
            d->weg = 1; sterne++; ton(T_STERN);
            glitzer((int)(d->x - kam) + 4, boden(d->x) - d->hoch - 5, 6);
        } else if (d->typ == I_HERZ) {
            d->weg = 1; ton(T_HERZ);
            if (herzen < STUFE_HERZEN[stufe]) herzen++; else sterne += 10;
            glitzer((int)(d->x - kam) + 4, boden(d->x) - d->hoch - 5, 12);
        } else if (!unverw) {
            spiel_treffer++; spiel_treffer_typ = d->typ; spiel_treffer_x = d->x - kam - MX;
            herzen--; unverw = 100; autsch = 40; tempo *= 0.4f; ton(T_AUTSCH);
            for (i = 0; i < 10; i++) teilchen(MX + 10, py - 15, (zuff() - 0.5f) * 3, -zuff() * 2.5f, F_WEISS, 25, 0);
            if (herzen <= 0) { herzen = 0; ton(T_SCHADE); wechsel(Z_SCHADE); menu_wahl = 0; return; }
            break;
        }
    }
    if (unverw > 0) unverw--;

    /* Hinweise (Pfeil ueber Merle) */
    hinweis_art = 0;
    for (i = 0; i < nd; i++) {
        Ding *d = &dinge[i];
        float dist = d->x - (kam + MX + 15);
        if (d->typ >= I_STERN || d->x + ding_breite(d->typ) < kam + MX) continue;
        if (dist < 95 && dist > -10) {
            int zeig = stufe == 0 || (stufe == 1 && (ueberkopf(d->typ) ? hinweis_runter : hinweis_hoch) < 3);
            if (zeig) hinweis_art = ueberkopf(d->typ) ? 2 : 1;
            if (dist < 1 && dist > -1 - tempo) { if (ueberkopf(d->typ)) hinweis_runter++; else hinweis_hoch++; }
        }
        break;
    }

    /* Ziel */
    if (kam + MX > ziel_x + 10) {
        ton(T_ZIEL); wechsel(Z_GESCHAFFT); konfetti(70);
    }
}

static int geschichte_szene(void);
/* welches Musikstueck gerade passt */
static int musik_soll(void)
{
    static const int strecke_musik[STRECKEN] = {0, 1, 2, 3, 4, 5, 6};
    switch (zustand) {
    case Z_TITEL: return 0;
    case Z_RAETSEL: return 8;                       /* Pinos Huetten */
    case Z_SCHATZ: case Z_ENDE: case Z_NAME: case Z_BESTE: return 9;           /* Fest */
    case Z_GESCHICHTE: { int g = geschichte_szene();
        return g == SZ_WEIHNACHT ? 10 : g == SZ_SCHLUSS || g == SZ_MAERCHEN ? 11 : g == SZ_SCHATZ || g == SZ_ENDE ? 9 : 7; }   /* Knopf erzaehlt */
    default: return strecke_musik[strecke];
    }
}

int spiel_tick(const Eingabe *ein)
{
    Eingabe e = *ein;
    int ok_neu;
    if (spiel_auto) autopilot(&e);
    ok_neu = gedrueckt(e.ok, alt.ok);
    tick_nr++; ztimer++;
    musik_wahl(musik_soll());
    if (zustand == Z_SPIEL || zustand == Z_PAUSE || zustand == Z_GESCHAFFT || zustand == Z_SCHADE) ruf_tick(); else if (zustand != Z_INTRO) ruf_reset();
    if (zustand != Z_GESCHICHTE && pal_hell < 64) { pal_hell += 4; if (pal_hell > 64) pal_hell = 64; }
    teilchen_tick();

    switch (zustand) {
    case Z_TITEL:
        kam += 1.2f;
        py = boden(kam + MX);
        {   /* Menue: Los geht's / (Weiterspielen) / Schwierigkeit / Bestenliste / Ende */
            int n = erreicht > 0 ? 5 : 4, punkt;
            if (gedrueckt(e.hoch, alt.hoch)) { menu_wahl = (menu_wahl + n - 1) % n; ton(T_KLICK); }
            if (gedrueckt(e.runter, alt.runter)) { menu_wahl = (menu_wahl + 1) % n; ton(T_KLICK); }
            if (menu_wahl >= n) menu_wahl = 0;
            punkt = (n == 4 && menu_wahl > 0) ? menu_wahl + 1 : menu_wahl;   /* 0 Los, 1 Weiter, 2 Stufe, 3 Bestenliste, 4 Ende */
            if (punkt == 2 && (gedrueckt(e.rechts, alt.rechts) || ok_neu)) { stufe = (stufe + 1) % 3; ton(T_KLICK); ok_neu = 0; }
            if (punkt == 2 && gedrueckt(e.links, alt.links)) { stufe = (stufe + 2) % 3; ton(T_KLICK); }
            if (gedrueckt(e.zurueck, alt.zurueck)) return 0;
            if (ok_neu && punkt == 3) { ton(T_OK); beste_neu = -1; wechsel(Z_BESTE); break; }
            if (ok_neu && punkt == 4) return 0;
            if (ok_neu && (punkt == 0 || punkt == 1)) {
                ton(T_OK); strecke = punkt == 1 ? erreicht : 0; sterne = 0; neuer_rekord = 0;
                strecke_start();
                if (strecke == 0) geschichte_kette3(SZ_MAERCHEN, SZ_PROLOG, SZ_ANFANG, NACH_INTRO);
                else geschichte_start(szene_vor_strecke(strecke), NACH_INTRO);
            }
        }
        break;
    case Z_GESCHICHTE:
        geschichte_tick(&e);
        break;
    case Z_INTRO:
        if ((ok_neu && ztimer > 20) || ztimer > 60 * 4) { ton(T_OK); wechsel(Z_SPIEL); }
        if (gedrueckt(e.zurueck, alt.zurueck)) { wechsel(Z_PAUSE); menu_wahl = 0; }
        break;
    case Z_SPIEL:
        if (gedrueckt(e.zurueck, alt.zurueck)) { wechsel(Z_PAUSE); menu_wahl = 0; ton(T_KLICK); break; }
        if (ART3D[strecke]) fahrt_logik(&e); else spiel_logik(&e);
        if (zustand == Z_SPIEL) ruf_regie();
        break;
    case Z_RAETSEL:
        if (gedrueckt(e.zurueck, alt.zurueck)) { musik_lautstaerke(100); strecke = 0; look = 0; paletten_strecke(0); wechsel(Z_TITEL); break; }
        if (raetsel_tick(&e)) {
            strecke++; strecke_start();
            geschichte_start(szene_vor_strecke(strecke), NACH_INTRO);
        }
        break;
    case Z_PAUSE:
        if (gedrueckt(e.hoch, alt.hoch) || gedrueckt(e.runter, alt.runter)) { menu_wahl ^= 1; ton(T_KLICK); }
        if (gedrueckt(e.zurueck, alt.zurueck)) { wechsel(Z_SPIEL); break; }
        if (ok_neu) {
            ton(T_OK);
            if (menu_wahl == 0) wechsel(Z_SPIEL);
            else { strecke = 0; look = 0; huegelig = 0; paletten_strecke(0); wechsel(Z_TITEL); }
        }
        break;
    case Z_GESCHAFFT:
        if (ART3D[strecke]) { pos3 += tempo3; tempo3 *= 0.97f; }
        else { kam += tempo; tempo *= 0.97f; }
        if (ztimer % 25 == 0 && ztimer < 150) konfetti(15);
        if ((ok_neu && ztimer > 60) || ztimer > 60 * 5) {
            ton(T_OK);
            if (strecke < STRECKEN - 1) {
                if (strecke + 1 > erreicht) { erreicht = strecke + 1; rekord_speichern(); }
                wechsel(Z_RAETSEL); paletten_strecke(0); raetsel_start(strecke);
            } else {
                erreicht = 0; rekord_speichern();      /* durchgespielt: naechstes Mal von vorn */
                geschichte_kette(SZ_FINALE, SZ_SCHATZ, NACH_SCHATZ);
            }
        }
        break;
    case Z_SCHADE:
        if (gedrueckt(e.hoch, alt.hoch) || gedrueckt(e.runter, alt.runter)) { menu_wahl ^= 1; ton(T_KLICK); }
        if (ok_neu && ztimer > 30) {
            ton(T_OK);
            if (menu_wahl == 0) { sterne = sterne_start; strecke_start(); wechsel(Z_INTRO); }
            else { strecke = 0; look = 0; huegelig = 0; paletten_strecke(0); wechsel(Z_TITEL); }
        }
        break;
    case Z_SCHATZ:
        if (truhe_offen < 0) {
            if (gedrueckt(e.links, alt.links) && truhe_wahl > 0) { truhe_wahl--; ton(T_KLICK); }
            if (gedrueckt(e.rechts, alt.rechts) && truhe_wahl < 2) { truhe_wahl++; ton(T_KLICK); }
            if ((ok_neu || gedrueckt(e.hoch, alt.hoch)) && ztimer > 20) {
                static const int bonus[4] = {100, 50, 30, 20};
                truhe_offen = truhe_wahl; ztimer = 0; ton(T_TRUHE);
                truhe_bonus = bonus[truhe_inhalt[truhe_wahl]];
                glitzer(60 + truhe_wahl * 88 + 12, 120, 30);
            }
        } else {
            if (ztimer < 60 && ztimer % 6 == 0) glitzer(60 + truhe_offen * 88 + 12, 125, 4);
            if (ztimer == 90) { sterne += truhe_bonus; konfetti(60); }
            if (ok_neu && ztimer > 150) {
                ton(T_OK);
                if (sterne > rekord) { rekord = sterne; neuer_rekord = 1; rekord_speichern(); }
                geschichte_kette3(SZ_ENDE, SZ_WEIHNACHT, SZ_SCHLUSS, NACH_ENDE);
            }
        }
        break;
    case Z_ENDE:
        if (ztimer % 40 == 0) konfetti(20);
        if ((ok_neu && ztimer > 60) || gedrueckt(e.zurueck, alt.zurueck)) {
            ton(T_OK);
            if (beste_platz(sterne)) { name_start(); wechsel(Z_NAME); }
            else { beste_neu = -1; wechsel(Z_BESTE); }
        }
        break;
    case Z_NAME:
        if (ztimer % 50 == 0) konfetti(6);
        if (name_tick(&e, ok_neu)) { beste_eintragen(name_ein, sterne, stufe); wechsel(Z_BESTE); konfetti(60); }
        break;
    case Z_BESTE:
        if ((ok_neu && ztimer > 30) || gedrueckt(e.zurueck, alt.zurueck)) {
            ton(T_OK); beste_neu = -1; strecke = 0; look = 0; huegelig = 0; paletten_strecke(0); kam = 0; wechsel(Z_TITEL);
        }
        break;
    }
    alt = e;
    return 1;
}

void spiel_debug_start(int n)
{
    /* 0..6 Strecke, 10 Schatzrunde (nach der letzten Strecke), 11..16 Huetten, 20+k Erzaehlszene k */
    stufe = 0; sterne = 0; neuer_rekord = 0;
    if (n == 9) {   /* Endbild mit Sternen (Bestenliste testen) */
        sterne = 120 + (int)(tick_nr % 50); look = 2; paletten_strecke(2); wechsel(Z_ENDE); return;
    }
    if (n == 10) {
        strecke = STRECKEN - 1; strecke_start(); pos3 = 290.0f; wechsel(Z_GESCHAFFT); ztimer = 400;
    } else if (n >= 20) {
        int k = n - 20, i;
        strecke = 0;
        for (i = 0; i < STRECKEN; i++) if (szene_vor_strecke(i) == k) strecke = i;
        if (k == SZ_FINALE || k == SZ_SCHATZ || k >= SZ_ENDE) strecke = STRECKEN - 1;
        strecke_start();
        geschichte_start(k, k == SZ_FINALE ? NACH_SCHATZ_KETTE : k == SZ_SCHATZ ? NACH_SCHATZ : k >= SZ_ENDE && k != SZ_MAERCHEN ? NACH_ENDE : NACH_INTRO);
    } else if (n >= 11) {
        strecke = n - 11; strecke_start(); wechsel(Z_RAETSEL); paletten_strecke(0);
        raetsel_start(strecke);
    } else { strecke = n; strecke_start(); wechsel(Z_INTRO); }
}

/* ================= Zeichnen der Welt ================= */
static void tanne(int x, int y, int h, int c1, int c2, int schnee)
{
    int j, w;
    vlinie(x, y - 3, y, F_HOLZ2);
    for (j = 0; j < h; j++) {
        int stufe_ = (j * 3) / h;               /* drei Etagen */
        int jj = j - stufe_ * h / 3;
        w = (jj * (2 + stufe_)) / 3 + 1 + stufe_ * 2;
        if (w > h / 2) w = h / 2;
        {
            int yy = y - h + j - 3;
            int k;
            for (k = -w; k <= w; k++) px(x + k, yy, k < 0 ? c1 : c2);
            if (schnee && jj < 2) for (k = -w; k <= w; k++) px(x + k, yy, schnee);
        }
    }
}

#include "effekte.c"

static void himmel(int bis)
{
    int y;
    for (y = 0; y < bis; y++) memset(fb + y * W, P_HIMMEL + (y * 63) / (bis - 1 > 0 ? bis - 1 : 1), W);
}

static void berge(float par, int basis, int amp, int c, int kappe, float f1, float f2)
{
    int x, y;
    for (x = 0; x < W; x++) {
        float wx = x + kam * par;
        int top = basis - (int)(amp * (0.6f + 0.4f * sinf(wx * f1)) * (0.5f + 0.5f * fabsf(sinf(wx * f2 + 0.5f))));
        for (y = top; y < basis + 30 && y < H; y++) px(x, y, (y - top < 4 && kappe) ? kappe : c);
    }
}

static void baumreihe(float par, int y, int abst, int hmin, int hvar, int c1, int c2, int schnee)
{
    int i0 = (int)(kam * par) / abst - 1, i;
    for (i = i0; i < i0 + W / abst + 3; i++) {
        unsigned h = (unsigned)(i * 2654435761u);
        int x = i * abst - (int)(kam * par) + (int)(h >> 28) - 8;
        tanne(x, y + (int)((h >> 20) & 3), hmin + (int)((h >> 12) % (unsigned)hvar), c1, c2, schnee);
    }
}

static void welt_eissee(void)
{
    int x, y;
    himmel(126);
    /* Sonne und Wolken */
    kreis(250, 30, 12, F_GELB); kreis(250, 30, 9, F_WEISS);
    licht(250, 30, 40, L_WARM);
    for (x = 0; x < 4; x++) {
        int wx = ((x * 97 + 30) - (int)(kam * 0.05f)) % 400;
        if (wx < -40) wx += 400;
        kreis(wx, 28 + x * 9, 7, F_WEISS); kreis(wx + 9, 25 + x * 9, 9, F_WEISS); kreis(wx + 19, 29 + x * 9, 6, F_WEISS);
    }
    berge(0.08f, 112, 46, F_SCHNEE3, F_WEISS, 0.021f, 0.009f);
    berge(0.18f, 120, 24, F_EIS2, F_SCHNEE2, 0.033f, 0.013f);
    baumreihe(0.35f, 126, 19, 14, 10, F_TANNE, F_TANNE2, F_WEISS);
    /* Ufer */
    rechteck(0, 126, W, 4, F_WEISS);
    rechteck(0, 130, W, 2, F_SCHNEE2);
    /* Eisflaeche mit Spiegelungen */
    for (y = 132; y < H; y++) {
        int c = P_SEE + ((y - 132) * 15) / (H - 132);
        memset(fb + y * W, c, W);
    }
    for (y = 0; y < 22; y++) {
        int yy = 136 + (y * y) / 4;
        float par = 0.3f + (yy - 132) / 60.0f;
        int off = (int)(kam * par + y * 53) % 90;
        if (yy >= H) break;
        for (x = -off; x < W; x += 90) {
            int l = 6 + (y * 7) % 20;
            int k;
            for (k = 0; k < l; k++) px(x + k, yy, y % 3 == 0 ? F_WEISS : F_EIS1);
        }
    }
}

static void welt_wald(void)
{
    int x, y;
    himmel(120);
    kreis(70, 104, 16, F_ORANGE); kreis(70, 104, 12, F_GELB);
    licht(70, 104, 50, L_WARM);
    berge(0.07f, 110, 50, F_LILA, F_ROSA, 0.018f, 0.011f);
    baumreihe(0.22f, 118, 13, 12, 10, F_TANNE2, F_TANNE2, F_SCHNEE3);
    rechteck(0, 118, W, 4, F_SCHNEE3);
    baumreihe(0.45f, 130, 22, 22, 14, F_TANNE, F_TANNE2, F_WEISS);
    /* Huegeliger Schneehang */
    for (x = 0; x < W; x++) {
        int gy = boden(kam + x);
        for (y = 122; y < gy - 4 && y < H; y++) px(x, y, (y > 128) ? F_SCHNEE2 : F_SCHNEE3);
        for (y = gy - 4; y < H; y++) {
            int k = ((y - gy) * 15) / 50, c;
            if (k > 15) k = 15;
            c = y - gy < 2 ? F_WEISS : P_SEE + k;
            px(x, y, c);
        }
        if (((x + (int)kam) % 37) < 2) px(x, gy + 8 + (x % 5), F_SCHNEE2);
    }
}

/* schnelles Polarlicht: Sinus aus Tabelle, je 2 Spalten gemeinsam, Farbe linear in Festkomma */
static float sin_tab[256];
static float sinus(float a)
{
    int i = (int)(a * (256.0f / 6.2831853f)) & 255;
    if (sin_tab[64] == 0.0f) { int k; for (k = 0; k < 256; k++) sin_tab[k] = sinf(k * 6.2831853f / 256.0f); }
    return sin_tab[i];
}
static void polarlicht(void)
{
    int x, y;
    float t;
    if (licht_staerke < 0.05f) return;
    t = tick_nr * 0.02f;
    for (x = 0; x < W; x += 2) {
        float wx = x + kam * 0.05f;
        int mitte = 46 + (int)(16 * sinus(wx * 0.017f + t) + 8 * sinus(wx * 0.041f - t * 1.3f));
        float st = 0.55f + 0.45f * sinus(wx * 0.09f + t * 2.0f) * sinus(wx * 0.023f - t);
        int len = (int)(26 + 18 * st), k0 = (int)(31 * 256 * st), dk = k0 / len, k = k0;
        int yy = mitte + 8;
        for (y = 0; y < len && k > 3 * 256; y++, yy--, k -= dk)
            if (yy >= 0 && yy < 110) { unsigned char c = P_LICHT + (k >> 8); fb[yy * W + x] = c; fb[yy * W + x + 1] = c; }
        dk = k0 / 8; k = k0 - dk;
        for (y = 1; y < 8 && k > 3 * 256; y++, k -= dk) {
            int q = mitte + 8 + y;
            if (q >= 0 && q < H) { unsigned char c = P_LICHT + (k >> 8); fb[q * W + x] = c; fb[q * W + x + 1] = c; }
        }
    }
}

/* Polarlicht-Farben wandern zwischen Gruen, Tuerkis und Lila */
static void licht_farben(void)
{
    float t = tick_nr * 0.01f, m = 0.5f + 0.5f * sinf(t), k = licht_staerke;
    int r = (int)(8 + 30 * (1 - m) * 0.4f + 20 * m * m), g = (int)(63 - 20 * m), b = (int)(36 + 24 * m);
    if (r > 63) r = 63;
    if (b > 63) b = 63;
    verlauf(P_LICHT, 32, 3, 5, 16, 3 + (int)((r - 3) * k), 5 + (int)((g - 5) * k), 16 + (int)((b - 16) * k));
}

static void welt_nacht(void)
{
    int x, y, i;
    licht_farben();
    himmel(130);
    for (i = 0; i < 70; i++) {
        unsigned h = (unsigned)(i * 2654435761u);
        int sx = (int)((h >> 8) % W), sy = (int)((h >> 18) % 110);
        sx = (sx - (int)(kam * 0.02f) + W * 4) % W;
        px(sx, sy, ((tick_nr / 8 + i) % 11) ? F_WEISS : F_SCHNEE3);
    }
    polarlicht();
    licht(270, 25, 34, L_KALT);
    kreis(268, 26, 11, F_SCHNEE2); kreis(272, 23, 10, F_WEISS);
    px(268, 28, F_SCHNEE3); px(275, 20, F_SCHNEE3); px(270, 22, F_SCHNEE3);
    berge(0.08f, 118, 44, F_BLAU, F_SCHNEE3, 0.02f, 0.012f);
    baumreihe(0.3f, 130, 17, 14, 12, F_DUNKEL, F_DUNKEL, F_SCHNEE3);
    rechteck(0, 130, W, 2, F_SCHNEE3);
    for (y = 132; y < H; y++) memset(fb + y * W, P_SEE + ((y - 132) * 15) / (H - 132), W);
    /* Spiegelung des Polarlichts im Eis */
    for (y = 134; y < H; y += 3) {
        float par = 0.2f + (y - 132) / 50.0f;
        for (x = 0; x < W; x += 2) {
            float wx = x + kam * par;
            float st = 0.5f + 0.5f * sinf(wx * 0.05f + tick_nr * 0.04f + y);
            if (st > 0.86f) { px(x, y, P_LICHT + 18 - (y - 132) / 6); px(x + 1, y, P_LICHT + 14 - (y - 132) / 6); }
        }
    }
}

/* Hindernisse und Sterne */
static int vorne_pass;
static void ding_zeichnen(const Ding *d)
{
    int sx = (int)(d->x - kam), gy = boden(d->x), i;
    if (d->weg || sx < -60 || sx > W + 10) return;
    if (vorne_pass && d->typ != H_LEINE && d->typ != H_ZAPFEN) return;
    switch (d->typ) {
    case H_BROCKEN: bild(&D_EISBROCKEN, sx, gy - 10 + 1); break;
    case H_HAUFEN: bild(&D_SCHNEEHAUFEN, sx, gy - 8 + 1); break;
    case H_STUMPF: bild(&D_STUMPF, sx, gy - 11 + 1); break;
    case H_SCHNEEMANN: bild(&D_SCHNEEMANN, sx, gy - 22 + 1); break;
    case H_LEINE: {
        /* Tor schraeg zur Bahn: linker Pfosten vorn (vor Merle), rechter hinten */
        static const int fc[] = {F_ROT, F_GELB, F_BLAU, F_GRUEN, F_JACKEP};
        int oben_h = gy - 64, oben_v = gy - 52, unten = gy - KOPF_FREI - 6;
        if (vorne_pass) { rechteck(sx - 1, oben_v, 4, gy + 6 - oben_v, F_HOLZ); vlinie(sx - 1, oben_v, gy + 6, F_HOLZ2); kreis(sx + 1, oben_v, 2, F_ROT); break; }
        rechteck(sx + 41, oben_h, 3, gy - 5 - oben_h, F_HOLZ2); kreis(sx + 42, oben_h, 1, F_ROT);
        for (i = 0; i <= 41; i++) {
            int y0 = oben_v + (oben_h - oben_v) * i / 41;
            int yy = y0 + 2 + (int)((unten - y0 - 2) * sinf(i / 41.0f * 3.1416f));
            px(sx + 1 + i, yy, F_LINIE);
            if (i % 8 == 3 && i < 38) {
                int c = fc[(i / 8) % 5], k;
                for (k = 0; k < 6; k++) { int bb = 3 - k / 2; linie(sx + 1 + i - bb + 2, yy + k, sx + 1 + i + bb + 2, yy + k, c); }
            }
        }
        break;
    }
    case H_AST: {
        int unten = gy - KOPF_FREI;
        rechteck(sx + 36, 0, 6, unten - 8, F_HOLZ2);
        for (i = 0; i < 46; i++) {
            int dick = 3 + (i > 30 ? 2 : 0);
            int yy = unten - 10 + (46 - i) / 10;
            vlinie(sx + i, yy - dick, yy, F_HOLZ);
            /* Nadeln */
            vlinie(sx + i, yy + 1, yy + 3 + (i % 3), F_TANNE);
            vlinie(sx + i, yy + 4 + (i % 3), yy + 6 + ((i * 7) % 3), F_TANNE2);
            px(sx + i, yy - dick - 1, F_WEISS); px(sx + i, yy - dick - 2, (i % 4) ? F_WEISS : F_SCHNEE2);
        }
        break;
    }
    case H_ZAPFEN: {
        /* Eistor: linke Saeule vorn, rechte Saeule und Dach hinten */
        int unten = gy - KOPF_FREI, oben = gy - 62;
        if (vorne_pass) {
            rechteck(sx - 2, oben + 4, 7, gy + 6 - oben - 4, F_EIS2); vlinie(sx - 2, oben + 4, gy + 6, F_WEISS); vlinie(sx + 4, oben + 4, gy + 6, F_EIS3);
            break;
        }
        rechteck(sx + 36, oben - 4, 6, gy - 5 - oben + 4, F_EIS3); vlinie(sx + 36, oben - 4, gy - 5, F_EIS1);
        rechteck(sx, oben, 42, 7, F_EIS1); linie(sx, oben, sx + 41, oben - 4, F_WEISS);
        for (i = 6; i < 36; i += 4) {
            int l = unten - (oben + 7) - ((i * 5) % 7);
            linie(sx + i, oben + 7, sx + i + 1, oben + 7 + l, F_EIS1);
            linie(sx + i + 2, oben + 7, sx + i + 1, oben + 7 + l, F_EIS2);
            px(sx + i + 1, oben + 7 + l, F_WEISS);
        }
        break;
    }
    case I_STERN: {
        int y = gy - d->hoch - 10 + (int)(2 * sinf(tick_nr * 0.12f + d->x * 0.1f));
        bild(&D_STERN, sx, y);
        if ((tick_nr / 6 + (int)d->x) % 17 == 0) px(sx + 7, y + 1, F_WEISS);
        break;
    }
    case I_HERZ: {
        int y = gy - d->hoch - 8 + (int)(3 * sinf(tick_nr * 0.1f));
        bild(&D_HERZ, sx, y);
        break;
    }
    }
}

static void ziel_zeichnen(void)
{
    int sx = (int)(LAENGE - kam), gy = boden(LAENGE), i, j;
    if (sx < -60 || sx > W + 10) return;
    if (vorne_pass) { rechteck(sx, gy - 70, 4, 76, F_ROT); return; }
    rechteck(sx + 56, gy - 70, 4, 65, F_ROT);
    for (j = 0; j < 2; j++)
        for (i = 0; i < 15; i++)
            rechteck(sx + i * 4, gy - 72 + j * 4, 4, 4, ((i + j) & 1) ? F_WEISS : F_LINIE);
    text(sx + 14, gy - 92, "ZIEL", F_GELB, 1);
}

static void merle_zeichnen(int x, int fussy)
{
    const Bild *b;
    if (unverw && (unverw / 4) & 1) return;
    if (look == 1 && zustand != Z_TITEL) {
        b = duckt ? &M_SCHLITTEN_DUCK : &M_SCHLITTEN;
        if (autsch > 20) b = &M_AUTSCH;
    } else if (autsch > 20) b = &M_AUTSCH;
    else if (!am_boden) b = &M_SPRUNG;
    else if (duckt) b = &M_DUCK;
    else b = ((tick_nr / (tempo > 2.5f ? 9 : 13)) & 1) ? &M_LAUF1 : &M_LAUF2;
    bild(b, x, fussy - b->h + 1);
}

static void hud(void)
{
    char s[32];
    int i, px0 = 216, pw = 96, p;
    for (i = 0; i < STUFE_HERZEN[stufe]; i++) {
        if (i < herzen) bild(&D_HERZ, 4 + i * 11, 4);
        else bild_farbe(&D_HERZ, 4 + i * 11, 4, F_GRAU);
    }
    bild(&D_STERN, 112, 3);
    sprintf(s, "%d", sterne);
    text(124, 1, s, F_GELB, 1);
    /* Fortschritt */
    rechteck(px0 - 1, 7, pw + 2, 5, F_LINIE);
    rechteck(px0, 8, pw, 3, F_SCHNEE3);
    p = ART3D[strecke] && zustand != Z_TITEL ? (int)(fahrt_fortschritt() * pw) : (int)((kam + MX) * pw / LAENGE);
    if (p > pw) p = pw;
    rechteck(px0, 8, p, 3, F_JACKEP);
    for (i = 0; i < 4; i++) { px(px0 + pw - 2 + (i & 1), 4 + i, F_ROT); }
    bild(&D_KOPF, px0 + p - 4, 2);
}

static void kasten(int x, int y, int w, int h)
{
    rechteck(x + 2, y + 2, w, h, F_LINIE);
    rechteck(x, y, w, h, F_DUNKEL);
    rechteck(x, y, w, 1, F_TUERKIS); rechteck(x, y + h - 1, w, 1, F_TUERKIS);
    rechteck(x, y, 1, h, F_TUERKIS); rechteck(x + w - 1, y, 1, h, F_TUERKIS);
}

static void welt(void)
{
    int i;
    if (look == 0) welt_eissee();
    else if (look == 1) welt_wald();
    else welt_nacht();
    ziel_zeichnen();
    for (i = 0; i < nd; i++) ding_zeichnen(&dinge[i]);
}
/* Vordere Torpfosten nach Merle zeichnen: so faehrt sie sichtbar durch das Tor */
static void vordergrund(void)
{
    int i;
    vorne_pass = 1;
    ziel_zeichnen();
    for (i = 0; i < nd; i++) ding_zeichnen(&dinge[i]);
    vorne_pass = 0;
}

static void titel(void)
{
    static const char *const punkte[5] = {"Los geht's!", NULL, NULL, "Bestenliste", "Ende"};
    char s[40], w[40];
    int i, y0 = 92, n = erreicht > 0 ? 5 : 4;
    float wipp = sinf(tick_nr * 0.06f) * 3;
    strecke = 0; look = 0; huegelig = 0;
    welt_eissee();
    merle_zeichnen(MX, boden(kam + MX));
    flocken(0.4f, F_WEISS, F_SCHNEE2);
    text_mitte(8 + (int)wipp, "Merles", F_JACKEP, 2);
    text_mitte(40 + (int)wipp, "Winterflitzer", F_WEISS, 3);
    for (i = 0; i < n; i++) {
        int punkt = (n == 4 && i > 0) ? i + 1 : i;
        const char *p = punkte[punkt];
        int c = (i == menu_wahl) ? F_GELB : F_WEISS;
        if (punkt == 1) { sprintf(w, "Weiter: %s", STRECKE_NAME[erreicht]); p = w; }
        if (punkt == 2) { sprintf(s, "%s %s %s", (menu_wahl == i) ? "←" : " ", STUFE_NAME[stufe], (menu_wahl == i) ? "→" : " "); p = s; }
        text_mitte(y0 + i * 15, p, c, 1);
        if (i == menu_wahl) {
            int x = (W - textbreite(p, 1)) / 2 - 16 + (int)(2 * sinf(tick_nr * 0.2f));
            bild(&D_STERN, x, y0 + i * 15 + 3);
        }
    }
    if (rekord > 0) { sprintf(s, "Rekord: %d Sterne", rekord); text_mitte(168, s, F_GELB, 1); }
    text_mitte(184, "↑↓ wählen   Enter = los", F_SCHNEE2, 1);
}

static void truhen_zeichnen(void)
{
    static const char *const namen[4] = {"Die Winterkrone!", "Ein Sternenberg!", "Ein Kuschel-Pinguin!", "Heißer Kakao!"};
    static const int bonus[4] = {100, 50, 30, 20};
    char s[48];
    int i;
    welt_wald();
    text_mitte(10, "Schatzrunde!", F_GELB, 2);
    if (truhe_offen < 0) text_mitte(44, "Welche Truhe nimmst du?", F_WEISS, 1);
    for (i = 0; i < 3; i++) {
        int x = 60 + i * 88, y = 128;
        int auf = truhe_offen >= 0 && (i == truhe_offen || ztimer > 200);
        if (auf) {
            int hub = i == truhe_offen ? (ztimer < 40 ? ztimer / 2 : 20) : 14;
            const Bild *b = NULL;
            bild_gross(&D_TRUHE_AUF, x - 12, y, 2);
            switch (truhe_inhalt[i]) {
            case 0: b = &D_KRONE; break;
            case 2: b = &D_PINGUIN; break;
            case 3: b = &D_TASSE; break;
            }
            if (truhe_inhalt[i] == 1) {
                bild_gross(&D_STERN, x - 10, y - 14 - hub, 2); bild_gross(&D_STERN, x + 10, y - 16 - hub, 2); bild_gross(&D_STERN, x, y - 30 - hub, 2);
            } else if (b) {
                bild_gross(b, x + 12 - b->w, y - b->h * 2 - hub + 4, 2);
            }
        } else bild_gross(&D_TRUHE, x - 12, y, 2);
        if (truhe_offen < 0 && i == truhe_wahl) {
            int hy = y - 36 + (int)(3 * sinf(tick_nr * 0.2f));
            text(x + 8, hy, "↓", F_GELB, 2);
        }
    }
    if (truhe_offen >= 0 && ztimer > 50) {
        text_mitte(44, namen[truhe_inhalt[truhe_offen]], F_WEISS, 1);
        sprintf(s, "+%d Sterne", bonus[truhe_inhalt[truhe_offen]]);
        text_mitte(62, s, F_GELB, 1);
    }
    if (truhe_offen < 0) text_mitte(182, "← →  aussuchen   Enter = öffnen", F_WEISS, 1);
    else if (ztimer > 150) text_mitte(182, "Enter = weiter", F_WEISS, 1);
    {
        const Bild *m = &M_WINK;
        bild(m, 12, 160 - m->h);
    }
}

void spiel_zeichnen(void)
{
    char s[64];
    switch (zustand) {
    case Z_TITEL:
        titel();
        break;
    case Z_INTRO:
        if (ART3D[strecke]) welt3(1);
        else { welt(); merle_zeichnen(MX, (int)py); }
        if (look != 1 && look != 4) flocken(0.6f, F_WEISS, F_SCHNEE2);
        kasten(36, 30, 248, 126);
        sprintf(s, "Strecke %d von %d", strecke + 1, STRECKEN);
        text_mitte(38, s, F_SCHNEE2, 1);
        text_mitte(56, STRECKE_NAME[strecke], F_GELB, 2);
        text_mitte(90, look == 5 ? "Mit dem Bob!" : (look == 1 || look == 3) ? "Mit dem Schlitten!" : "Auf Schlittschuhen!", F_WEISS, 1);
        if (ART3D[strecke]) {
            text_mitte(106, look == 4 ? "Duck dich unter den Eiszapfen!" : look == 5 ? "Fahr über die gelben Pfeile!"
                            : look == 6 ? "Weich den Schneebällen aus!" : "Fahr durch die Tore!", F_JACKEP, 1);
            text(52, 124, "← → Spur", F_WEISS, 1);
            text(130, 124, "↑ hüpfen", F_WEISS, 1);
            text(208, 124, "↓ ducken", F_WEISS, 1);
        } else {
            text(64, 112, "↑ springen", F_WEISS, 1);
            text(168, 112, "↓ ducken", F_WEISS, 1);
        }
        text_mitte(160, "Enter = los!", (ztimer / 20) & 1 ? F_GELB : F_WEISS, 1);
        hud();
        break;
    case Z_GESCHICHTE:
        geschichte_zeichnen();
        break;
    case Z_RAETSEL:
        raetsel_zeichnen();
        teilchen_zeichnen();
        break;
    case Z_SPIEL:
    case Z_PAUSE:
    case Z_SCHADE:
    case Z_GESCHAFFT:
        if (ART3D[strecke]) {
            welt3(1);
            teilchen_zeichnen();
            if (look == 6) { flocken(1.2f + (kamx - spx) * 0.5f, F_WEISS, F_SCHNEE2); grosse_flocken(14, 1.4f); windboeen(5, -1); }
            else if (look != 1 && look != 4) { flocken(0.2f + (kamx - spx) * 0.5f, F_WEISS, F_SCHNEE2); grosse_flocken(look == 5 ? 0 : 5, 0.2f); }
            if (zustand == Z_SPIEL && turbo > 60) text_mitte(64, "Turbo!", (tick_nr / 4) & 1 ? F_GELB : F_ORANGE, 2);
            hud();
            ruf_zeichnen();
            if (zustand == Z_SPIEL && hinweis3 && (tick_nr / 10) & 1) text(W / 2 - 8 + (int)((spx - kamx) * 38), 60, hinweis3, F_GELB, 2);
            if (zustand == Z_SPIEL && tor_text > 0) text_mitte(64, "Tor! +3", F_GELB, 2);
            if (zustand == Z_SPIEL && autsch > 25) text_mitte(40, "Autsch!", F_WEISS, 1);
        } else {
            welt();
            if (zustand == Z_GESCHAFFT) {
                if (look == 1) merle_zeichnen(MX + ztimer / 3, (int)py);
                else bild(&M_WINK, MX + (ztimer < 90 ? ztimer / 3 : 30), (int)py - M_WINK.h + 1);
            } else merle_zeichnen(MX, (int)py);
            vordergrund();
            teilchen_zeichnen();
            if (look != 1) flocken(0.4f + tempo * 0.5f, F_WEISS, F_SCHNEE2);
            else flocken(0.3f + tempo * 0.5f, F_WEISS, F_SCHNEE3);
            hud();
            ruf_zeichnen();
            if (zustand == Z_SPIEL && hinweis_art && (tick_nr / 10) & 1)
                text(MX + 4, (int)py - 60, hinweis_art == 1 ? "↑" : "↓", F_GELB, 2);
            if (zustand == Z_SPIEL && autsch > 25) text(MX + 20, (int)py - 50, "Autsch!", F_WEISS, 1);
        }
        if (zustand == Z_PAUSE) {
            kasten(80, 60, 160, 80);
            text_mitte(68, "Pause", F_GELB, 2);
            text_mitte(100, "Weiterfahren", menu_wahl == 0 ? F_GELB : F_WEISS, 1);
            text_mitte(118, "Zum Menü", menu_wahl == 1 ? F_GELB : F_WEISS, 1);
        }
        if (zustand == Z_SCHADE) {
            kasten(50, 50, 220, 100);
            text_mitte(58, "Oh nein!", F_GELB, 2);
            text_mitte(92, "Keine Herzen mehr.", F_WEISS, 1);
            text_mitte(114, "Nochmal versuchen", menu_wahl == 0 ? F_GELB : F_WEISS, 1);
            text_mitte(130, "Zum Menü", menu_wahl == 1 ? F_GELB : F_WEISS, 1);
        }
        if (zustand == Z_GESCHAFFT) {
            text_mitte(40, "Geschafft!", F_GELB, 3);
            sprintf(s, "Super, Merle!  %d Sterne", sterne);
            text_mitte(96, s, F_WEISS, 1);
            if (ART3D[strecke]) { sprintf(s, "Tore: %d von %d", tore, tore_max); text_mitte(114, s, F_JACKEP, 1); }
        }
        break;
    case Z_SCHATZ:
        truhen_zeichnen();
        teilchen_zeichnen();
        break;
    case Z_NAME:
        name_zeichnen();
        break;
    case Z_BESTE:
        beste_zeichnen();
        break;
    case Z_ENDE:
        welt_nacht();
        teilchen_zeichnen();
        flocken(0.3f, F_WEISS, F_SCHNEE3);
        text_mitte(14, "Super, Merle!", F_GELB, 3);
        text_mitte(66, "Du bist die", F_WEISS, 1);
        text_mitte(84, "Winterflitzer-Meisterin!", F_JACKEP, 1);
        bild(&D_STERN, 116, 112);
        sprintf(s, "%d Sterne", sterne);
        text(130, 109, s, F_GELB, 1);
        if (neuer_rekord) text_mitte(130, "Neuer Rekord!", (ztimer / 15) & 1 ? F_GELB : F_WEISS, 1);
        else { sprintf(s, "Rekord: %d", rekord); text_mitte(130, s, F_SCHNEE2, 1); }
        bild(&M_WINK, 150, 190 - M_WINK.h);
        bild(&D_KRONE, 155, 190 - M_WINK.h - 6);
        break;
    }
    if (zustand == Z_TITEL) teilchen_zeichnen();
}

#include "geschichte.c"

static void schatz_start(void)
{
    int i, krone = zuf(3), j = 0;
    wechsel(Z_SCHATZ); truhe_wahl = 1; truhe_offen = -1;
    for (i = 0; i < 3; i++) truhe_inhalt[i] = (i == krone) ? 0 : 1 + (j++ + zuf(2)) % 3;
    if (truhe_inhalt[0] == truhe_inhalt[1] || truhe_inhalt[1] == truhe_inhalt[2] || truhe_inhalt[0] == truhe_inhalt[2]) {
        j = 1; for (i = 0; i < 3; i++) if (i != krone) truhe_inhalt[i] = j++;
    }
    look = 1; huegelig = 0; paletten_strecke(1);
}

/* nach einer Erzaehlszene */
static void geschichte_weiter(void)
{
    stimme_stop();
    sprecher_mund = 0;
    licht_staerke = 1.0f;
    if (g_folge >= 0) { int f = g_folge, f2 = g_folge2; geschichte_start(f, g_nach); g_folge = f2; g_folge2 = -1; return; }
    if (g_nach == NACH_SCHATZ_KETTE) { geschichte_start(SZ_SCHATZ, NACH_SCHATZ); return; }
    if (g_nach == NACH_INTRO) { paletten_strecke(look); wechsel(Z_INTRO); }
    else if (g_nach == NACH_SCHATZ) schatz_start();
    else { look = 2; paletten_strecke(2); wechsel(Z_ENDE); konfetti(80); }
}

#include "beste.c"
#include "fahrt3d.c"
#include "raetsel.c"

/* Titelbild fuer die Dave Box (nur PC-Vorschau) */
void spiel_cover(void)
{
    int i;
    strecke = 0; paletten_strecke(0); kam = 300; tick_nr = 40;
    welt_eissee();
    flocken(0.4f, F_WEISS, F_SCHNEE2);
    bild_gross(&D_SCHNEEMANN, 250, 160 - 44, 2);
    bild_gross(&D_EISBROCKEN, 146, 161 - 20, 2);
    for (i = -3; i <= 3; i++) bild(&D_STERN, 156 + i * 15, 84 + abs(i) * abs(i) * 2);
    bild_gross(&M_SPRUNG, 136, 76, 2);
    for (i = 0; i < 12; i++) teilchen(110 + zuf(20), 150 + zuf(8), -zuff() * 2, -zuff(), F_WEISS, 30, 0);
    teilchen_zeichnen();
    text_mitte(4, "Merles", F_JACKEP, 2);
    text_mitte(32, "Winterflitzer", F_WEISS, 3);
}

/* Hochformat-Cover: alles in der Mitte (x 85..235), wird danach ausgeschnitten */
void spiel_cover_hoch(void)
{
    int i;
    strecke = 0; paletten_strecke(0); kam = 520; tick_nr = 40;
    welt_eissee();
    flocken(0.4f, F_WEISS, F_SCHNEE2);
    text_mitte(4, "Merles", F_JACKEP, 2);
    text_mitte(34, "Winter-", F_WEISS, 2);
    text_mitte(62, "flitzer", F_WEISS, 2);
    bild_gross(&D_EISBROCKEN, 150, 164, 2);
    for (i = -2; i <= 2; i++) bild(&D_STERN, 164 + i * 15, 100 + abs(i) * abs(i) * 3);
    bild_gross(&M_SPRUNG, 136, 98, 2);
    bild_gross(&D_SCHNEEMANN, 200, 180 - 44, 2);
    bild(&D_HERZ, 96, 170); bild(&D_HERZ, 108, 174);
}


/* Schachtel-Bild (Hochformat, x 85..235): Nacht, Mond mit Schlitten, Knopf, Merle, Pino */
void spiel_schachtel(void)
{
    int i;
    strecke = 6; look = 6; paletten_strecke(6); kam = 40; tick_nr = 52;
    welt_nacht();
    licht(122, 116, 44, L_KALT);
    fkreis(122, 116, 21, F_SCHNEE3); fkreis(122, 116, 20, F_SCHNEE2); fkreis(119, 113, 16, F_WEISS);
    fkreis(113, 121, 3, F_SCHNEE2); fkreis(128, 108, 2, F_SCHNEE2);
    schlitten_zeichnen(146, 118, 6, 1, 1);
    for (i = -2; i <= 2; i++) {
        int x = 158 + i * 12, y = 142 - (4 - i * i) * 2;
        licht(x + 4, y + 4, 8, L_GOLD);
        bild(&D_STERN, x, y);
    }
    knopf_zeichnen(214, 206, 0, 0, 0);
    pino_buehne(166, 184, 0, 0);
    bild_gross(&M_SCHLITTEN, 94, 128, 2);
    for (i = 0; i < 30; i++) teilchen(98 + zuf(30), 182 + zuf(4), -zuff() * 2, -zuff(), F_WEISS, 40, 0);
    for (i = 0; i < 6; i++) teilchen_tick();
    teilchen_zeichnen();
    grosse_flocken(10, 0.3f);
}

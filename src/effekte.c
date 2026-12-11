/* Merles Winterflitzer – Licht- und Wettereffekte (wird in spiel.c eingebunden).
   VGA hat nur 256 Farben, deshalb arbeitet das Licht mit Tabellen: Zu jeder Farbe steht dort
   die naechste Farbe, die "etwas heller und waermer" (oder kaelter, roter, dunkler) ist.
   So kann man ueber jedes Bild einen weichen Lichtschein oder Schatten legen. */

/* feste Zusatzfarben (werden nie von den Strecken umgefaerbt) */
#define P_ROT 176          /* 8 Stufen Weihnachtsrot, dunkel -> hell */
#define P_FLAMME 184       /* 8 Stufen Kerzenlicht, orange -> cremeweiss */
#define P_REH 192          /* 8 Stufen Rentierbraun */
#define P_GOLD 200         /* 8 Stufen Gold */
#define P_TANNE 208        /* 8 Stufen Tannengruen */
#define P_HAUT 216         /* 4 Stufen Gesicht */

enum { L_WARM, L_KALT, L_ROT, L_DUNKEL, L_GOLD, L_ARTEN };
static unsigned char ltab[L_ARTEN][2][256];
int pal_hell = 64;
int test_aus;                             /* nur zum Messen: 1 = Licht aus, 2 = Wetter aus, 4 = Vignette aus */                 /* fuer Ueberblendungen: 0 = schwarz, 64 = normal */
static unsigned char kandidat[256];
static int kandidaten;

static void zusatzfarben(void)
{
    verlauf(P_ROT, 8, 20, 2, 4, 63, 30, 28);
    verlauf(P_FLAMME, 8, 63, 26, 4, 63, 62, 48);
    verlauf(P_REH, 8, 14, 7, 3, 50, 34, 20);
    verlauf(P_GOLD, 8, 30, 18, 2, 63, 60, 30);
    verlauf(P_TANNE, 8, 2, 12, 8, 20, 44, 26);
    verlauf(P_HAUT, 4, 46, 30, 24, 63, 50, 42);
    /* Zwischenfarben, damit Lichtschein weich aussieht */
    verlauf(40, 8, 14, 16, 34, 34, 30, 40);        /* Nachtblau -> warmes Lila-Grau */
    verlauf(48, 8, 38, 32, 38, 63, 58, 40);        /* -> warmes Creme */
    verlauf(56, 8, 46, 56, 63, 63, 63, 52);        /* Tageslicht */
    verlauf(224, 8, 24, 18, 30, 63, 44, 24);       /* Kerzenschein auf Dunkel */
    verlauf(232, 8, 20, 28, 40, 54, 62, 63);       /* kaltes Mondlicht */
    verlauf(240, 8, 30, 10, 22, 63, 34, 30);       /* rotes Leuchten */
    verlauf(248, 8, 34, 46, 58, 58, 62, 63);       /* hellblau */
}

/* Lichttabellen aus der aktuellen Palette bauen (nach jedem Palettenwechsel) */
static void licht_tabellen(void)
{
    static const signed char ziel[L_ARTEN][3] = {{63, 54, 30}, {36, 58, 63}, {63, 14, 10}, {0, 2, 10}, {63, 50, 10}};
    static const float staerke[L_ARTEN][2] = {{0.20f, 0.42f}, {0.20f, 0.42f}, {0.18f, 0.34f}, {0.30f, 0.52f}, {0.22f, 0.42f}};
    int a, s, i, k;
    kandidaten = 0;
    for (i = 0; i < 256; i++)       /* Farben, die sich nie aendern (Polarlicht-Stufen wandern) */
        if (i < 64 || (i >= P_HIMMEL && i < P_LICHT) || (i >= P_SEE && i < P_SEE + 16) || (i >= P_FLAMME && i < P_REH) || (i >= P_GOLD && i < P_HAUT + 4) || i >= 224)
            kandidat[kandidaten++] = (unsigned char)i;
    for (a = 0; a < L_ARTEN; a++)
        for (s = 0; s < 2; s++)
            for (i = 0; i < 256; i++) {
                float f = staerke[a][s];
                int r = (int)(pal[i * 3] + (ziel[a][0] - pal[i * 3]) * f);
                int g = (int)(pal[i * 3 + 1] + (ziel[a][1] - pal[i * 3 + 1]) * f);
                int b = (int)(pal[i * 3 + 2] + (ziel[a][2] - pal[i * 3 + 2]) * f);
                long best = 1L << 30; int bi = i;
                if (a != L_DUNKEL) { r += 3; g += 3; b += 3; }    /* Licht macht immer etwas heller */
                for (k = 0; k < kandidaten; k++) {
                    int c = kandidat[k];
                    long dr = pal[c * 3] - r, dg = pal[c * 3 + 1] - g, db = pal[c * 3 + 2] - b;
                    long d = dr * dr * 3 + dg * dg * 4 + db * db * 2;
                    if (d < best) { best = d; bi = c; }
                }
                ltab[a][s][i] = (unsigned char)bi;
            }
}

/* weicher Lichtschein: innen stark, aussen schwach und gerastert.
   Schnell: je Zeile werden die Grenzen der Ringe einmal ausgerechnet, dann ganze Stuecke umgefaerbt. */
static void licht_stueck(unsigned char *z, int x0, int x1, int y, int ring, const unsigned char *t0, const unsigned char *t1)
{
    int x;
    if (x0 < 0) x0 = 0;
    if (x1 > W - 1) x1 = W - 1;
    if (x1 < x0) return;
    switch (ring) {
    case 0: for (x = x0; x <= x1; x++) z[x] = t1[t0[z[x]]]; break;
    case 1: for (x = x0; x <= x1; x++) z[x] = t1[z[x]]; break;
    case 2: for (x = x0; x <= x1; x++) z[x] = t0[z[x]]; break;
    case 3: if (y & 1) { for (x = x0; x <= x1; x++) z[x] = t0[z[x]]; break; }
            /* fallthrough */
    default: for (x = x0 + ((x0 + y) & 1); x <= x1; x += 2) z[x] = t0[z[x]];
    }
}
#define LICHT_RMAX 96
static signed char *licht_form[LICHT_RMAX + 1];     /* je Radius: Breiten der 5 Ringe fuer jede Zeile (einmal berechnet) */
static const signed char *licht_breiten(int r)
{
    static const int grenze[5] = {2, 5, 10, 13, 16};
    if (!licht_form[r]) {
        int dy, k;
        signed char *t = malloc((size_t)(r + 1) * 5);
        if (!t) return NULL;
        for (dy = 0; dy <= r; dy++)
            for (k = 0; k < 5; k++) {
                float q = (float)r * r * grenze[k] / 16.0f - (float)dy * dy;
                t[dy * 5 + k] = (signed char)(q > 0 ? (int)sqrtf(q) : -1);
            }
        licht_form[r] = t;
    }
    return licht_form[r];
}
static void licht(int cx, int cy, int r, int art)
{
    const unsigned char *t0 = ltab[art][0], *t1 = ltab[art][1];
    const signed char *form;
    int y, k, w[5];
    if ((test_aus & 1) || r < 2 || cx + r < 0 || cx - r >= W || cy + r < 0 || cy - r >= H) return;
    if (r > LICHT_RMAX) r = LICHT_RMAX;
    if (r > 127) r = 127;
    form = licht_breiten(r);
    if (!form) return;
    for (y = cy - r < 0 ? 0 : cy - r; y <= cy + r && y < H; y++) {
        unsigned char *z = fb + y * W;
        const signed char *f = form + (y < cy ? cy - y : y - cy) * 5;
        for (k = 0; k < 5; k++) w[k] = f[k];
        for (k = 4; k >= 0; k--) {
            int innen;
            if (w[k] < 0) continue;
            innen = k > 0 ? w[k - 1] : -1;
            if (innen < 0) { licht_stueck(z, cx - w[k], cx + w[k], y, k, t0, t1); break; }
            licht_stueck(z, cx - w[k], cx - innen - 1, y, k, t0, t1);
            licht_stueck(z, cx + innen + 1, cx + w[k], y, k, t0, t1);
        }
    }
}
/* weicher Schatten unter Figuren */
static void schatten(int cx, int cy, int rx, int ry)
{
    int y, x;
    if (rx < 1 || ry < 1) return;
    for (y = -ry; y <= ry; y++) {
        int yy = cy + y, wa, wi, x0, x1;
        float f = 1.0f - (float)(y * y) / (ry * ry), fi = 0.43f - (float)(y * y) / (ry * ry);
        unsigned char *z;
        if ((unsigned)yy >= H || f <= 0) continue;
        z = fb + yy * W;
        wa = (int)(rx * sqrtf(f)); wi = fi > 0 ? (int)(rx * sqrtf(fi)) : -1;
        x0 = cx - wa < 0 ? 0 : cx - wa; x1 = cx + wa > W - 1 ? W - 1 : cx + wa;
        for (x = x0; x <= x1; x++)
            if (x >= cx - wi && x <= cx + wi) z[x] = ltab[L_DUNKEL][1][z[x]];
            else if (((x + yy) & 1) || (x - cx < wa - 3 && cx - x < wa - 3)) z[x] = ltab[L_DUNKEL][0][z[x]];
    }
}
/* Lichtstrahlen (schraeg von oben), z. B. Mondlicht oder Sonnenstrahlen durch die Baeume */
static void strahlen(int x0, int breite, int neig, int y_bis, int art, int phase)
{
    int i, y;
    for (i = 0; i < 4; i++) {
        int bx = x0 + i * breite * 2 + (int)(6 * sinf(tick_nr * 0.01f + i * 1.7f + phase)), bw = breite - i * 2;
        if (bw < 3) bw = 3;
        for (y = 0; y < y_bis; y++) {
            int x, xs = bx + y * neig / 16, st = y < y_bis - 20 ? 0 : 1;
            unsigned char *z = fb + y * W;
            for (x = xs; x < xs + bw; x++)
                if ((unsigned)x < W && (((x + y) & 1) || st == 0) && ((x + y + i) % 3 != 0)) z[x] = ltab[art][0][z[x]];
        }
    }
}
/* dunkle Bildraender (wie bei einer alten Kamera) */
static signed char vig_rand[H][2];
static void vignette(int stark)
{
    int y, x;
    if (test_aus & 4) return;
    if (!vig_rand[0][0]) {
        for (y = 0; y < H; y++) {
            float dy = (y - H / 2) / (float)(H / 2), q;
            q = 1.0f - dy * dy * 0.9f;
            vig_rand[y][0] = (signed char)(q < 0 ? 60 : 60 - (int)(56 * sqrtf(q)) + 2);
            vig_rand[y][1] = (signed char)(vig_rand[y][0] / 2);
        }
    }
    for (y = 0; y < H; y++) {
        int b = vig_rand[y][0] * stark / 4, b2 = vig_rand[y][1] * stark / 4;
        unsigned char *z = fb + y * W;
        for (x = 0; x < b; x++) {
            int dunkel = x < b2;
            if (dunkel || ((x + y) & 1)) z[x] = ltab[L_DUNKEL][0][z[x]];
            if (dunkel || ((x + y) & 1)) z[W - 1 - x] = ltab[L_DUNKEL][0][z[W - 1 - x]];
        }
    }
}

/* ---------- Wetter ---------- */
#define BOEEN 14
static float boe_x[BOEEN], boe_y[BOEEN], boe_v[BOEEN];
/* Windboeen: lange helle Striche, die schnell durchs Bild ziehen (richtung -1 = nach links) */
static void windboeen(int anzahl, int richtung)
{
    int i, k;
    if (anzahl > BOEEN) anzahl = BOEEN;
    for (i = 0; i < anzahl; i++) {
        if (boe_v[i] == 0 || boe_x[i] < -80 || boe_x[i] > W + 80) {
            boe_v[i] = 5 + zuff() * 6;
            boe_x[i] = richtung < 0 ? W + zuf(120) : -zuf(120);
            boe_y[i] = 10 + zuf(160);
        }
        boe_x[i] += boe_v[i] * richtung;
        {
            int x0 = (int)boe_x[i], y0 = (int)boe_y[i], l = (int)(boe_v[i] * 5);
            for (k = 0; k < l; k++) {
                int x = x0 - k * richtung, y = y0 + (int)(3 * sinf((x0 - k) * 0.05f + i));
                if ((unsigned)x < W && (unsigned)y < H && (k & 1) == 0)
                    fb[y * W + x] = ltab[L_KALT][k < l / 3 ? 1 : 0][fb[y * W + x]];
            }
        }
    }
}
/* grosse Flocken ganz vorne (2x2 bzw. 3x3) mit Wind */
#define GF 36
static float gfx[GF], gfy[GF], gfv[GF];
static void grosse_flocken(int anzahl, float wind)
{
    int i;
    if (anzahl > GF) anzahl = GF;
    if (test_aus & 2) return;
    for (i = 0; i < anzahl; i++) {
        if (gfv[i] == 0) { gfx[i] = zuf(W); gfy[i] = zuf(H); gfv[i] = 1.2f + zuff() * 1.3f; }
        gfy[i] += gfv[i];
        gfx[i] += -wind * gfv[i] * 1.6f + sinf(gfy[i] * 0.04f + i) * 0.5f;
        if (gfy[i] > H + 3) { gfy[i] = -4; gfx[i] = zuf(W + 80) - 40; }
        if (gfx[i] < -4) gfx[i] += W + 8;
        if (gfx[i] > W + 4) gfx[i] -= W + 8;
        {
            int x = (int)gfx[i], y = (int)gfy[i];
            px(x, y, F_WEISS); px(x + 1, y, F_WEISS); px(x, y + 1, F_SCHNEE2); px(x + 1, y + 1, F_WEISS);
            if (gfv[i] > 2.2f) { px(x - 1, y, F_SCHNEE2); px(x + 2, y + 1, F_SCHNEE2); px(x, y - 1, F_SCHNEE2); px(x + 1, y + 2, F_SCHNEE2); }
        }
    }
}
/* Schnee glitzert am Boden (kleine Sternchen blitzen auf) */
static void boden_glitzern(int y0, int y1, int menge)
{
    int i;
    for (i = 0; i < menge; i++) {
        unsigned h = (unsigned)((i + 7) * 2654435761u);
        int x = (int)((h >> 7) % W), y = y0 + (int)((h >> 17) % (unsigned)(y1 - y0));
        int phase = (int)((tick_nr / 3 + (h >> 24)) % 40);
        if (phase < 4) {
            int l = phase == 1 || phase == 2 ? 2 : 1;
            px(x, y, F_WEISS);
            if (l > 1) { px(x - 1, y, F_WEISS); px(x + 1, y, F_WEISS); px(x, y - 1, F_WEISS); px(x, y + 1, F_WEISS); }
            if (phase == 1) { px(x - 2, y, F_SCHNEE2); px(x + 2, y, F_SCHNEE2); }
        }
    }
}
/* Atemwoelkchen / Dampf: kleine helle Kreise, die aufsteigen */
static void dampf(int x, int y, int t)
{
    int k;
    for (k = 0; k < 3; k++) {
        int a = (t + k * 20) % 60;
        if (a < 50) {
            int r = 1 + a / 14;
            int xx = x + a / 5 + (int)(2 * sinf(a * 0.2f)), yy = y - a / 2;
            if (a < 30) fkreis(xx, yy, r, F_WEISS); else { px(xx, yy, F_SCHNEE2); px(xx + 1, yy, F_SCHNEE2); }
        }
    }
}

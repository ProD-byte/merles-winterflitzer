/* Merles Winterflitzer – Pseudo-3D-Fahrten (wird in spiel.c eingebunden).
   Merle von hinten, drei Spuren, Kurven und Huegel, Tore zum Durchfahren,
   Hindernisse zum Ausweichen oder Drueberspringen, Leinen/Aeste quer zum Drunterducken. */

#define F3 150.0f           /* Brennweite */
#define HOR 84              /* Horizont */
#define KAMH 2.5f           /* Kamerahoehe */
#define PZ 3.9f             /* Abstand Kamera -> Merle */
#define SEGL 0.5f
#define LAENGE3 290.0f
#define NSEG3 780           /* LAENGE3 / SEGL + Reserve */
#define SICHT 112           /* sichtbare Segmente */
#define BAHN 1.7f           /* halbe Bahnbreite */
#define QUER_H 1.0f         /* Unterkante der Querleine */
#define PXE 24.0f           /* Bildpunkte je Welteinheit bei den Figuren */

enum { T3_TOR, T3_QUER, T3_BROCKEN, T3_HAUFEN, T3_SCHNEEMANN, T3_STERN, T3_HERZ, T3_TANNE, T3_PINGUIN, T3_FAHNE, T3_ZIEL,
       T3_ZAPFEN, T3_KRISTALL, T3_GLITZER, T3_DECKZAPFEN, T3_PFEIL, T3_SCHNEEBALL };
/* Looks der 3D-Strecken: 0 Eissee, 3 grosse Abfahrt, 4 Kristallhoehle, 5 Bobbahn, 6 Nordwind-Jagd (Nacht) */
#define DECKE 3.3f          /* Hoehe der Hoehlendecke */
static int schneeball_zeit;
static int schlitten3(void) { return look == 3 || look == 5; }
typedef struct { int typ; float z, x, h; int weg; } D3;
#define MAX3 900
static D3 d3[MAX3];
static int n3;
static float seg_kurve[NSEG3], seg_hoehe[NSEG3], seg_xx[NSEG3], seg_kurs[NSEG3];
static float seg_clip[SICHT + 2];
static float sh, svy;
static int spur;
static const float STUFE_TEMPO3[3] = {0.105f, 0.135f, 0.165f};
static const float STUFE_ABSTAND3[3] = {11.0f, 8.5f, 6.8f};

static float bahn(const float *a, float z)
{
    float f = z / SEGL;
    int i = (int)f;
    if (i < 0) return a[0];
    if (i >= NSEG3 - 1) return a[NSEG3 - 1];
    f -= i;
    return a[i] + (a[i + 1] - a[i]) * f;
}
/* Bahnmitte relativ zur Blickrichtung der Kamera in Entfernung d */
static float mitte3(float d) { return bahn(seg_xx, pos3 + d) - bahn(seg_xx, pos3) - bahn(seg_kurs, pos3) * d; }
static float kamera_y(void) { return KAMH + bahn(seg_hoehe, pos3 + PZ); }
static void proj(float d, float wx, float wy, float *sx, float *sy, float *s)
{
    float k = F3 / d;
    *s = k;
    *sx = W / 2 + (mitte3(d) + wx - kamx) * k;
    *sy = HOR + (kamera_y() - bahn(seg_hoehe, pos3 + d) - wy) * k;
}

static void d3_dazu(int typ, float z, float x, float h)
{
    if (n3 < MAX3) { d3[n3].typ = typ; d3[n3].z = z; d3[n3].x = x; d3[n3].h = h; d3[n3].weg = 0; n3++; }
}
static int d3_vergleich(const void *a, const void *b)
{
    float d = ((const D3 *)a)->z - ((const D3 *)b)->z;
    return d < 0 ? -1 : d > 0;
}

static void fahrt_bauen(void)
{
    int i, n = 0, herz = 0;
    float z, kmax = look == 3 ? 0.022f : look == 5 ? 0.034f : look == 4 ? 0.017f : 0.012f;
    zz = 4242 + strecke * 77 + stufe * 13;
    /* Kurven: Abschnitte mit weichem Ein- und Auslauf */
    memset(seg_kurve, 0, sizeof seg_kurve);
    for (i = 20; i < NSEG3 - 40;) {
        int len = 40 + zuf(60), j;
        float k = (zuf(3) - 1) * kmax * (0.5f + zuff() * 0.5f);
        if (i < 40) k = 0;
        for (j = 0; j < len && i + j < NSEG3; j++) seg_kurve[i + j] = k * sinf(3.14159f * j / len);
        i += len;
    }
    seg_kurs[0] = 0; seg_xx[0] = 0;
    for (i = 0; i < NSEG3 - 1; i++) {
        seg_kurs[i + 1] = seg_kurs[i] + seg_kurve[i] * SEGL;
        seg_xx[i + 1] = seg_xx[i] + seg_kurs[i] * SEGL;
    }
    for (i = 0; i < NSEG3; i++) {
        float zz_ = i * SEGL;
        seg_hoehe[i] = look == 3 ? 1.3f * sinf(zz_ * 0.045f) + 0.7f * sinf(zz_ * 0.11f + 1.0f)
                     : look == 5 ? 0.9f * sinf(zz_ * 0.06f) + 0.4f * sinf(zz_ * 0.15f)
                     : look == 4 ? 0.45f * sinf(zz_ * 0.07f) : 0;
        if (zz_ < 20) seg_hoehe[i] *= zz_ / 20;
    }
    /* Spielinhalt */
    n3 = 0; tore = 0; tore_max = 0;
    for (z = 18; z < LAENGE3 - 12; n++) {
        int r = zuf(10), k;
        float gap = STUFE_ABSTAND3[stufe] * (1.0f + zuff() * 0.6f);
        if (n < 2) r = 0;
        else if (n == 2) r = 4;
        else if (n == 4) r = 7;
        if (look == 5 && (r == 4 || r == 5)) {           /* Turbo-Pfeil, danach Sterne */
            int l = zuf(3) - 1;
            d3_dazu(T3_PFEIL, z, l, 0);
            for (k = 1; k <= 4; k++) d3_dazu(T3_STERN, z + k * 1.4f, l, 0.3f);
        } else if (look == 4 && r == 8) {                  /* zwei Eiszapfen-Reihen kurz hintereinander */
            d3_dazu(T3_ZAPFEN, z, 0, 0);
            d3_dazu(T3_ZAPFEN, z + 4.5f, 0, 0);
            for (k = -1; k <= 1; k++) d3_dazu(T3_STERN, z + 2.2f, k, 0.25f);
            z += 4;
        } else if (r < 4) {
            int l = zuf(3) - 1;
            d3_dazu(T3_TOR, z, l, 0); tore_max++;
            for (k = 1; k <= 3; k++) d3_dazu(T3_STERN, z - k * 1.2f, l, 0.3f);
        } else if (r < 7) {
            static const int typen[3][3] = {{T3_BROCKEN, T3_HAUFEN, T3_BROCKEN}, {T3_SCHNEEMANN, T3_HAUFEN, T3_BROCKEN}, {T3_KRISTALL, T3_KRISTALL, T3_BROCKEN}};
            int frei = zuf(3) - 1, l;
            int zwei = stufe > 0 && zuf(2);
            for (l = -1; l <= 1; l++) {
                if (l == frei) continue;
                if (!zwei && l != ((frei + 2) % 3) - 1) continue;
                d3_dazu(typen[look == 4 ? 2 : look == 3][zuf(3)], z, l, 0);
                d3_dazu(T3_STERN, z, l, 1.25f);
            }
            d3_dazu(T3_STERN, z, frei, 0.3f);
        } else if (r == 7) {
            d3_dazu(look == 4 ? T3_ZAPFEN : T3_QUER, z, 0, 0);
            for (k = -1; k <= 1; k++) d3_dazu(T3_STERN, z + 0.6f, k, 0.25f);
        } else {
            int l = zuf(3) - 1, dl = zuf(2) ? 1 : -1;
            for (k = 0; k < 6; k++) {
                d3_dazu(T3_STERN, z + k * 1.3f, l, 0.3f);
                if (k % 2 == 1) { l += dl; if (l > 1 || l < -1) { dl = -dl; l += 2 * dl; } }
            }
        }
        if (!herz && z > LAENGE3 / 2) { d3_dazu(T3_HERZ, z + gap * 0.5f, zuf(3) - 1, 0.35f); herz = 1; }
        z += gap;
    }
    d3_dazu(T3_ZIEL, LAENGE3, 0, 0);
    /* Deko am Rand */
    for (z = 2; z < LAENGE3 + 70; z += 2.2f + zuff() * 1.5f) {
        float s = zuf(2) ? 1 : -1;
        if (look == 4) {   /* Hoehle: Kristalle an den Waenden, Zapfen an der Decke */
            d3_dazu(T3_GLITZER, z, s * (BAHN + 0.8f + zuff() * 2.0f), 0.7f + zuff() * 0.9f);
            if (zuf(2)) d3_dazu(T3_DECKZAPFEN, z + 1, -s * (BAHN + 0.4f + zuff() * 2.5f), 0.6f + zuff() * 0.8f);
            continue;
        }
        d3_dazu(T3_TANNE, z, s * (BAHN + 1.0f + zuff() * 3.5f), 0);
        if (look == 3 && zuf(2)) d3_dazu(T3_TANNE, z + 1, -s * (BAHN + 0.9f + zuff() * 2.5f), 0);
        if (zuf(look == 5 ? 3 : 9) == 0) d3_dazu(T3_PINGUIN, z + 0.5f, -s * (BAHN + (look == 5 ? 1.2f : 0.6f)), 0);
        if ((look == 0 || look == 5) && zuf(3) == 0) d3_dazu(T3_FAHNE, z + 1, (zuf(2) ? 1 : -1) * (BAHN + 0.25f), 0);
    }
    qsort(d3, n3, sizeof d3[0], d3_vergleich);
}

static void fahrt_start(void)
{
    pos3 = 0; spx = 0; sh = 0; svy = 0; kamx = 0; spur = 0; tempo3 = 0.3f; tor_text = 0; turbo = 0; schneeball_zeit = 200;
    am_boden = 1; duckt = 0;
    fahrt_bauen();
}

static float fahrt_fortschritt(void) { float p = (pos3 + PZ) / LAENGE3; return p > 1 ? 1 : p; }

static void treffer3(int typ)
{
    int i;
    if (unverw) return;
    spiel_treffer++; spiel_treffer_typ = 100 + typ; spiel_treffer_x = 0;
    herzen--; unverw = 100; autsch = 40; tempo3 *= 0.35f; ton(T_AUTSCH);
    for (i = 0; i < 10; i++) teilchen(W / 2, 150, (zuff() - 0.5f) * 3, -zuff() * 2.5f, F_WEISS, 25, 0);
    if (herzen <= 0) { herzen = 0; ton(T_SCHADE); wechsel(Z_SCHADE); menu_wahl = 0; }
}

static float hoehe3(int typ)
{
    switch (typ) { case T3_BROCKEN: return 0.45f; case T3_HAUFEN: return 0.36f; case T3_SCHNEEMANN: return 0.95f;
                   case T3_KRISTALL: return 0.6f; case T3_SCHNEEBALL: return 0.5f; }
    return 0;
}
static int blockiert3(int t) { return t == T3_BROCKEN || t == T3_HAUFEN || t == T3_SCHNEEMANN || t == T3_KRISTALL || t == T3_SCHNEEBALL; }
static int quer3(int t) { return t == T3_QUER || t == T3_ZAPFEN; }
/* Schneeball: faellt vom Himmel, waehrend Merle naeher kommt */
static float ball_h(const D3 *d) { float h = (d->z - (pos3 + PZ) - 5.0f) * 0.4f; return h > 0 ? h : 0; }
/* Nordwind wirft Schneebaelle: sortiert in die Liste einfuegen */
static void schneeball_werfen(void)
{
    float z = pos3 + PZ + 24 + zuf(6);
    int l = zuf(3) ? spur : zuf(3) - 1, i;
    if (z > LAENGE3 - 8 || n3 >= MAX3) return;
    for (i = 0; i < n3; i++)   /* nicht direkt auf ein Hindernis oder Tor */
        if (fabsf(d3[i].z - z) < 1.5f && (blockiert3(d3[i].typ) || d3[i].typ == T3_TOR || quer3(d3[i].typ))) return;
    for (i = n3; i > 0 && d3[i - 1].z > z; i--) d3[i] = d3[i - 1];
    d3[i].typ = T3_SCHNEEBALL; d3[i].z = z; d3[i].x = l; d3[i].h = 0; d3[i].weg = 0;
    n3++;
}

static void fahrt_logik(const Eingabe *e)
{
    int i;
    float alt_pz = pos3 + PZ, pz, soll = STUFE_TEMPO3[stufe] * (1.0f + 0.06f * strecke);
    if (look == 3 || look == 5) soll -= (bahn(seg_hoehe, alt_pz + 1) - bahn(seg_hoehe, alt_pz)) * 0.08f;   /* bergab schneller */
    if (look == 5) soll *= 1.12f;
    if (turbo > 0) { turbo--; soll *= 1.45f; }
    if (look == 6 && --schneeball_zeit <= 0) {
        static const int abst[3] = {120, 90, 70};
        schneeball_werfen(); schneeball_zeit = abst[stufe] + zuf(50);
    }
    tempo3 += (soll - tempo3) * (turbo > 0 ? 0.06f : 0.02f);
    if (autsch > 0) autsch--;
    pos3 += tempo3;
    pz = pos3 + PZ;

    /* Spur wechseln */
    if (gedrueckt(e->links, alt.links) && spur > -1) { spur--; ton(T_KLICK); }
    if (gedrueckt(e->rechts, alt.rechts) && spur < 1) { spur++; ton(T_KLICK); }
    {
        float d = spur - spx;
        if (d > 0.11f) d = 0.11f;
        if (d < -0.11f) d = -0.11f;
        spx += d;
    }
    kamx += (spx * 0.55f - kamx) * 0.08f;

    /* Springen / Ducken */
    if (am_boden) {
        duckt = e->runter;
        if ((gedrueckt(e->hoch, alt.hoch) || gedrueckt(e->ok, alt.ok)) && !duckt) { svy = 0.155f; am_boden = 0; ton(T_SPRUNG); }
    } else {
        duckt = 0;
        sh += svy;
        svy -= e->runter ? 0.02f : 0.0086f;
        if (sh <= 0) { sh = 0; svy = 0; am_boden = 1; }
    }
    if (am_boden && tick_nr % 3 == 0)
        teilchen(W / 2 + (spx - kamx) * F3 / PZ + zuf(14) - 7, HOR + KAMH * F3 / PZ - 1, (zuff() - 0.5f) * 1.5f, -zuff() * 1.2f, look == 0 ? F_EIS1 : look == 4 ? F_TUERKIS : F_WEISS, 10 + zuf(8), 0);
    if (tor_text > 0) tor_text--;

    /* Was faehrt Merle gerade ueberquert? */
    for (i = 0; i < n3; i++) {
        D3 *d = &d3[i];
        float dx;
        if (d->z <= alt_pz - 0.4f) continue;
        if (d->z > pz + 0.4f) break;
        if (d->weg) continue;
        dx = fabsf(spx - d->x);
        switch (d->typ) {
        case T3_STERN:
            if (dx < 0.5f && fabsf(sh - d->h) < 0.6f && fabsf(d->z - pz) < 0.4f) {
                d->weg = 1; sterne++; ton(T_STERN); glitzer(W / 2 + (int)((spx - kamx) * 38), 120 - (int)(sh * 38), 5);
            }
            break;
        case T3_HERZ:
            if (dx < 0.5f && fabsf(sh - d->h) < 0.6f && fabsf(d->z - pz) < 0.4f) {
                d->weg = 1; ton(T_HERZ);
                if (herzen < STUFE_HERZEN[stufe]) herzen++; else sterne += 10;
                glitzer(W / 2, 120, 12);
            }
            break;
        default:
            if (d->z > alt_pz && d->z <= pz) {
                if (d->typ == T3_TOR) {
                    d->weg = 1;
                    if (dx < 0.47f) { tore++; sterne += 3; tor_text = 50; ton(T_HERZ); glitzer(W / 2 + (int)((spx - kamx) * 38), 110, 16); }
                    else d->weg = 2;    /* verpasst */
                } else if (quer3(d->typ)) {
                    if (!duckt) treffer3(d->typ);
                } else if (d->typ == T3_PFEIL) {
                    if (dx < 0.6f) { turbo = 100; ton(T_HERZ); sterne++; glitzer(W / 2, 150, 10); }
                } else if (blockiert3(d->typ)) {
                    if (dx < 0.62f && sh < hoehe3(d->typ) && !(d->typ == T3_SCHNEEBALL && ball_h(d) > 0.3f)) {
                        if (d->typ == T3_SCHNEEBALL) d->weg = 1;
                        treffer3(d->typ);
                    }
                } else if (d->typ == T3_ZIEL) {
                    ton(T_ZIEL); wechsel(Z_GESCHAFFT); konfetti(70);
                }
                if (zustand != Z_SPIEL) return;
            }
        }
    }
    if (unverw > 0) unverw--;

    /* Hinweise */
    hinweis3 = NULL;
    for (i = 0; i < n3; i++) {
        D3 *d = &d3[i];
        float dist = d->z - pz;
        if (dist < 0.3f) continue;
        if (dist > 13) break;
        if (quer3(d->typ)) { if (stufe < 2) hinweis3 = "↓"; break; }
        if (blockiert3(d->typ) && !d->weg && fabsf(d->x - spur) < 0.1f) {
            if (stufe < 2) {
                int l, frei = 9;
                for (l = -1; l <= 1; l++) {
                    int j, belegt = 0;
                    for (j = 0; j < n3; j++) if (blockiert3(d3[j].typ) && fabsf(d3[j].z - d->z) < 0.5f && fabsf(d3[j].x - l) < 0.1f) belegt = 1;
                    if (!belegt && (frei == 9 || abs(l - spur) < abs(frei - spur))) frei = l;
                }
                hinweis3 = frei == 9 ? "↑" : (frei < spur ? "←" : "→");
            }
            break;
        }
        if (d->typ == T3_TOR && !d->weg) {
            if (stufe == 0 && fabsf(d->x - spur) > 0.1f) hinweis3 = d->x < spur ? "←" : "→";
            break;
        }
    }
}

/* ---------- Zeichnen ---------- */
static void spanne(int y, int x0, int x1, int c)
{
    if ((unsigned)y >= H) return;               /* Schneeball-Schatten ganz vorn liegt unter dem Bildrand */
    if (x0 < 0) x0 = 0;
    if (x1 > W) x1 = W;
    if (x1 > x0) memset(fb + y * W + x0, c, x1 - x0);
}
static void bahnzeile(int y, float cx, float hw, int band)
{
    int c_aussen, c_rand, c_bahn, c_linie;
    float rand = hw * 0.07f + 1, lin = hw * 0.012f + 0.5f;
    if (look == 5) {   /* Bobbahn: breite Steilwand mit rotem Rand */
        float wand = hw * 0.42f + 2;
        spanne(y, 0, W, band ? F_WEISS : F_SCHNEE2);
        spanne(y, (int)(cx - hw - wand), (int)(cx + hw + wand), F_ROT);
        spanne(y, (int)(cx - hw - wand * 0.85f), (int)(cx + hw + wand * 0.85f), band ? F_EIS2 : F_EIS1);
        spanne(y, (int)(cx - hw - wand * 0.3f), (int)(cx + hw + wand * 0.3f), band ? F_EIS1 : F_SCHNEE2);
        spanne(y, (int)(cx - hw), (int)(cx + hw), band ? P_SEE + 1 : P_SEE + 3);
        if (band) {
            float o = hw * (0.5f / BAHN);
            spanne(y, (int)(cx - o - lin), (int)(cx - o + lin + 1), F_WEISS);
            spanne(y, (int)(cx + o - lin), (int)(cx + o + lin + 1), F_WEISS);
        }
        return;
    }
    if (look == 0) {
        c_aussen = band ? F_WEISS : F_SCHNEE2; c_rand = band ? F_BLAU : F_WEISS;
        c_bahn = band ? P_SEE + 2 : P_SEE + 5; c_linie = F_WEISS;
    } else if (look == 4) {
        c_aussen = band ? P_SEE + 12 : P_SEE + 14; c_rand = band ? F_TUERKIS : F_LILA;
        c_bahn = band ? P_SEE + 4 : P_SEE + 7; c_linie = F_TUERKIS;
    } else if (look == 6) {
        c_aussen = band ? F_SCHNEE3 : F_EIS3; c_rand = band ? F_TUERKIS : F_BLAU;
        c_bahn = band ? P_SEE + 3 : P_SEE + 6; c_linie = F_SCHNEE3;
    } else {
        c_aussen = band ? F_WEISS : F_SCHNEE2; c_rand = band ? F_ROT : F_WEISS;
        c_bahn = band ? F_SCHNEE3 : F_EIS1; c_linie = F_SCHNEE2;
    }
    spanne(y, 0, W, c_aussen);
    spanne(y, (int)(cx - hw - rand), (int)(cx + hw + rand), c_rand);
    spanne(y, (int)(cx - hw), (int)(cx + hw), c_bahn);
    if (band) {
        float o = hw * (0.5f / BAHN);
        spanne(y, (int)(cx - o - lin), (int)(cx - o + lin + 1), c_linie);
        spanne(y, (int)(cx + o - lin), (int)(cx + o + lin + 1), c_linie);
    }
}

static void hintergrund3(void)
{
    float alt_kam = kam;
    int x;
    kam = bahn(seg_kurs, pos3) * 900 + 2000;
    if (look == 6) licht_farben();
    himmel(HOR + 2);
    if (look == 4) {           /* Hoehle: dunkle Waende, ferner Lichtschein, leuchtende Kristalladern */
        int k, gx = W / 2 - (int)(bahn(seg_kurs, pos3) * 60) % 40;
        for (k = 0; k < 5; k++) fkreis(gx, HOR - 4, 34 - k * 7, P_LICHT + 6 + k * 5);
        for (x = 0; x < 14; x++) {
            unsigned h = (unsigned)(x * 2654435761u);
            int wx = (int)((h >> 8) % 420) - (int)(kam * 0.15f) % 420, wy = 30 + (int)((h >> 18) % 50);
            int glanz = ((tick_nr / 6 + x) % 9) == 0;
            if (wx < -20) wx += 420;
            kristall(wx, wy, 3 + (int)((h >> 4) % 4), 8 + (int)((h >> 12) % 10), (x & 1) ? F_LILA : F_TUERKIS, glanz ? F_WEISS : F_EIS1, H);
            if (x % 3 == 0) licht(wx, wy - 6, 12 + (int)(3 * sinf(tick_nr * 0.07f + x)), L_KALT);
        }
        rechteck(0, HOR + 1, W, 4, P_SEE + 13);
        kam = alt_kam;
        return;
    }
    if (look == 5) {           /* Bobbahn im Abendrot */
        fkreis(250, HOR - 6, 22, F_ORANGE); fkreis(250, HOR - 6, 17, F_GELB);
        licht(250, HOR - 6, 40, L_WARM);
        berge(0.07f, HOR - 4, 52, F_LILA, F_ROSA, 0.019f, 0.008f);
        berge(0.15f, HOR, 26, F_JACKE, F_ROSA, 0.03f, 0.012f);
        baumreihe(0.3f, HOR + 1, 12, 9, 8, F_TANNE2, F_DUNKEL, F_ROSA);
        rechteck(0, HOR + 1, W, 4, F_SCHNEE2);
        kam = alt_kam;
        return;
    }
    if (look == 6) {           /* Nacht mit Sternen, Polarlicht und dem Nordwind vorneweg */
        for (x = 0; x < 50; x++) {
            unsigned h = (unsigned)(x * 2654435761u);
            int sx = (int)(((h >> 8) % W + W * 4 - (int)(kam * 0.02f)) % W), sy = (int)((h >> 18) % (HOR - 10));
            px(sx, sy, ((tick_nr / 8 + x) % 11) ? F_WEISS : F_SCHNEE3);
        }
        polarlicht();
        berge(0.08f, HOR - 4, 40, F_BLAU, F_SCHNEE3, 0.02f, 0.012f);
        baumreihe(0.3f, HOR + 1, 15, 9, 8, F_DUNKEL, F_DUNKEL, F_SCHNEE3);
        rechteck(0, HOR + 1, W, 4, F_SCHNEE3);
        {   /* der Nordwind fliegt vor Merle her und pustet */
            float vor = 1.0f - fahrt_fortschritt();
            int nx = W / 2 + (int)(28 * sinf(tick_nr * 0.013f)) - (int)(bahn(seg_kurs, pos3) * 200) % 60;
            int ny = 26 + (int)(3 * sinf(tick_nr * 0.05f));
            nordwind_zeichnen(nx, ny, 9 + (int)((1.0f - vor) * 9), -1, 0, 1);
        }
        kam = alt_kam;
        return;
    }
    if (look == 0) {
        kreis(250, 22, 11, F_GELB); kreis(250, 22, 8, F_WEISS);
        licht(250, 22, 36, L_WARM);
        for (x = 0; x < 4; x++) {
            int wx = ((x * 97 + 30) - (int)(kam * 0.05f)) % 400;
            if (wx < -40) wx += 400;
            kreis(wx, 20 + x * 7, 6, F_WEISS); kreis(wx + 8, 17 + x * 7, 8, F_WEISS); kreis(wx + 17, 21 + x * 7, 5, F_WEISS);
        }
        berge(0.08f, HOR - 8, 40, F_SCHNEE3, F_WEISS, 0.021f, 0.009f);
        berge(0.18f, HOR - 2, 20, F_EIS2, F_SCHNEE2, 0.033f, 0.013f);
        baumreihe(0.35f, HOR + 1, 19, 10, 8, F_TANNE, F_TANNE2, F_WEISS);
    } else {
        kreis(60, 24, 12, F_GELB); kreis(60, 24, 9, F_WEISS);
        licht(60, 24, 36, L_WARM);
        berge(0.07f, HOR - 6, 56, F_SCHNEE3, F_WEISS, 0.017f, 0.008f);
        berge(0.16f, HOR, 28, F_EIS2, F_WEISS, 0.03f, 0.012f);
        baumreihe(0.3f, HOR + 1, 11, 9, 8, F_TANNE, F_TANNE2, F_WEISS);
    }
    rechteck(0, HOR + 1, W, 4, F_SCHNEE2);
    kam = alt_kam;
}

static void bahn_zeichnen(void)
{
    int i, y;
    float maxy = H, psx = 0, psy = 0, pw = 0, frac = fmodf(pos3, SEGL);
    for (i = 0; i < SICHT; i++) {
        float d = i * SEGL - frac + 1.0f, sx, sy, s, w;
        int band = ((int)((pos3 + d) / 1.5f)) & 1;
        proj(d, 0, 0, &sx, &sy, &s);
        w = BAHN * s;
        seg_clip[i] = maxy;
        if (i > 0 && sy < maxy) {
            int ya = (int)ceilf(sy), yb = (int)maxy;
            if (ya < 0) ya = 0;
            for (y = yb - 1; y >= ya; y--) {
                float t = (psy - sy) > 0.01f ? (y - sy) / (psy - sy) : 0;
                if (y >= H) continue;
                bahnzeile(y, sx + (psx - sx) * t, w + (pw - w) * t, band);
            }
            maxy = ya;
        }
        psx = sx; psy = sy; pw = w;
    }
    seg_clip[SICHT] = maxy;
    if (look == 4) {   /* Hoehlendecke: wie die Bahn, nur gespiegelt oben */
        float miny = 0, pcy = 0;
        for (i = 0; i < SICHT; i++) {
            float d = i * SEGL - frac + 1.0f, sx, sy, s2;
            int band = ((int)((pos3 + d) / 1.5f)) & 1;
            proj(d, 0, DECKE + 0.6f * sinf((pos3 + d) * 0.3f), &sx, &sy, &s2);
            if (i > 0 && sy > miny) {
                int ya = (int)miny, yb = (int)sy;
                if (ya < 0) ya = 0;
                if (yb > HOR - 1) yb = HOR - 1;
                for (y = ya; y < yb; y++) memset(fb + y * W, band ? P_HIMMEL + 6 : P_HIMMEL + 12, W);
                if (yb > ya && yb > 0 && band) memset(fb + (yb - 1) * W, P_HIMMEL + 20, W);
                miny = sy;
            }
            pcy = sy;
        }
        (void)pcy;
    }
}

static void bild_sk(const Bild *b, float cx, float by, float sk, int clip)
{
    int w = (int)(b->w * sk + 0.5f), h = (int)(b->h * sk + 0.5f), i, j, x0, y0;
    if (w < 1 || h < 1 || w > 400) return;
    x0 = (int)(cx - w / 2.0f); y0 = (int)by - h;
    for (j = 0; j < h; j++) {
        int yy = y0 + j, sy;
        const unsigned char *zeile;
        if (yy < 0 || yy >= H || yy >= clip) continue;
        sy = j * b->h / h;
        zeile = b->p + sy * b->w;
        for (i = 0; i < w; i++) {
            int xx = x0 + i, v;
            if ((unsigned)xx >= W) continue;
            v = zeile[i * b->w / w];
            if (v) fb[yy * W + xx] = v - 1;
        }
    }
}
static void balken(float x0, float y0, float x1, float y1, int c, int clip)   /* Rechteck mit Clip */
{
    int y, ya = (int)y0, yb = (int)y1;
    if (yb > clip) yb = clip;
    if (ya < 0) ya = 0;
    if (yb > H) yb = H;
    for (y = ya; y < yb; y++) spanne(y, (int)x0, (int)(x1 + 1), c);
}

/* Kristall: Saeule mit Spitze, links hell, rechts dunkel */
static void kristall(int cx, int by, int hw, int h, int c1, int c2, int clip)
{
    int y, spitze = h / 3 + 1;
    for (y = 0; y < h; y++) {
        int yy = by - h + y, w = y < spitze ? hw * y / spitze : hw;
        if (yy < 0 || yy >= clip || yy >= H) continue;
        spanne(yy, cx - w, cx, c1);
        spanne(yy, cx, cx + w + 1, c2);
        if (y < spitze) { px(cx - w, yy, F_WEISS); }
    }
}
/* Eiszapfen von oben (ytop) bis zur Spitze (ytip) */
static void zapfen(int cx, int ytop, int ytip, int hw, int clip)
{
    int y, h = ytip - ytop;
    if (h < 2) return;
    for (y = ytop; y < ytip; y++) {
        int w = hw * (ytip - y) / h;
        if (y < 0 || y >= clip || y >= H) continue;
        spanne(y, cx - w, cx + 1, F_EIS1);
        spanne(y, cx + 1, cx + w + 1, F_EIS2);
        px(cx - w, y, F_WEISS);
    }
}

static void d3_zeichnen(const D3 *d, int clip)
{
    float dd = d->z - pos3, sx, sy, s;
    if (dd < 1.0f) return;
    if ((d->typ == T3_STERN || d->typ == T3_HERZ || d->typ == T3_SCHNEEBALL) && d->weg) return;
    proj(dd, d->x, 0, &sx, &sy, &s);
    switch (d->typ) {
    case T3_TOR: {
        int c = d->weg == 1 ? F_GOLD : look == 4 ? (((int)d->z & 1) ? F_LILA : F_TUERKIS)
              : look == 6 ? (((int)d->z & 1) ? F_TUERKIS : F_GRUEN) : ((int)d->z & 1) ? F_ROT : F_BLAU;
        float pw = 0.07f * s + 1, l = sx - 0.55f * s, r = sx + 0.55f * s;
        balken(l - pw / 2, sy - 1.9f * s, l + pw / 2, sy, F_WEISS, clip);
        balken(r - pw / 2, sy - 1.9f * s, r + pw / 2, sy, F_WEISS, clip);
        balken(l, sy - 1.9f * s, r, sy - 1.45f * s, c, clip);
        balken(l, sy - 1.9f * s, r, sy - 1.83f * s, F_WEISS, clip);
        if (s > 12) bild_sk(&D_STERN, sx, sy - 1.5f * s, s / PXE * 0.9f, clip);
        break;
    }
    case T3_QUER: {
        float pw = 0.08f * s + 1, l = sx - (BAHN + 0.15f) * s, r = sx + (BAHN + 0.15f) * s, x;
        balken(l - pw, sy - 1.6f * s, l, sy, F_HOLZ, clip);
        balken(r, sy - 1.6f * s, r + pw, sy, F_HOLZ, clip);
        if (look == 0 || look == 5 || look == 6) {
            static const int fc[] = {F_ROT, F_GELB, F_BLAU, F_GRUEN, F_JACKEP};
            int k = 0;
            balken(l, sy - (QUER_H + 0.22f) * s, r, sy - (QUER_H + 0.18f) * s + 1, F_LINIE, clip);
            for (x = l + 0.05f * s; x < r - 0.2f * s; x += 0.32f * s, k++)
                balken(x, sy - (QUER_H + 0.2f) * s, x + 0.2f * s, sy - QUER_H * s, fc[k % 5], clip);
        } else {
            balken(l, sy - (QUER_H + 0.3f) * s, r, sy - QUER_H * s, F_HOLZ, clip);
            balken(l, sy - (QUER_H + 0.3f) * s, r, sy - (QUER_H + 0.24f) * s, F_WEISS, clip);
            balken(l, sy - (QUER_H + 0.06f) * s, r, sy - QUER_H * s, F_HOLZ2, clip);
        }
        break;
    }
    case T3_BROCKEN: bild_sk(&D_EISBROCKEN, sx, sy + 1, s / PXE * 1.1f, clip); break;
    case T3_ZAPFEN: {   /* Reihe Eiszapfen quer ueber die Bahn: drunter durchducken */
        float dsx, dsy, ds, x;
        int k = 0;
        proj(dd, d->x, DECKE, &dsx, &dsy, &ds);
        if (look != 4) dsy = sy - 2.6f * s;
        balken(sx - (BAHN + 0.3f) * s, dsy - 2, sx + (BAHN + 0.3f) * s, sy - (QUER_H + 0.75f) * s, F_EIS2, clip);
        for (x = sx - BAHN * s; x <= sx + BAHN * s; x += 0.3f * s, k++)
            zapfen((int)x, (int)(sy - (QUER_H + 0.8f) * s), (int)(sy - (QUER_H + ((k & 1) ? 0.12f : 0.0f)) * s), (int)(0.13f * s) + 1, clip);
        break;
    }
    case T3_DECKZAPFEN: {
        float dsx, dsy, ds;
        proj(dd, d->x, DECKE, &dsx, &dsy, &ds);
        zapfen((int)sx, (int)dsy - 3, (int)(dsy + d->h * s), (int)(0.14f * s) + 1, clip);
        break;
    }
    case T3_KRISTALL:
        kristall((int)(sx - 0.25f * s), (int)sy, (int)(0.12f * s) + 1, (int)(0.6f * s), F_TUERKIS, F_BLAU, clip);
        kristall((int)(sx + 0.2f * s), (int)sy, (int)(0.11f * s) + 1, (int)(0.5f * s), F_LILA, F_DUNKEL, clip);
        kristall((int)sx, (int)sy + 1, (int)(0.17f * s) + 1, (int)(0.85f * s), F_EIS1, F_LILA, clip);
        break;
    case T3_GLITZER: {
        int glanz = ((tick_nr / 5 + (int)(d->z * 3)) % 13) == 0;
        kristall((int)sx, (int)sy, (int)(0.2f * s) + 1, (int)(d->h * s), ((int)d->z & 1) ? F_LILA : F_TUERKIS, glanz ? F_WEISS : F_BLAU, clip);
        if (glanz && s > 10) glitzer((int)sx, (int)(sy - d->h * s), 1);
        break;
    }
    case T3_PFEIL: {   /* gelbe Turbo-Pfeile auf der Bahn */
        int k;
        for (k = 0; k < 2; k++) {
            float nsx, nsy, ns, fsx, fsy, fs;
            int y, c = ((tick_nr / 6 + k) & 1) ? F_GELB : F_ORANGE;
            proj(dd + k * 0.7f, d->x, 0, &nsx, &nsy, &ns);
            proj(dd + k * 0.7f + 0.6f, d->x, 0, &fsx, &fsy, &fs);
            if (nsy - fsy < 1) continue;
            for (y = (int)fsy; y < (int)nsy; y++) {
                float t = (y - fsy) / (nsy - fsy);
                float hw = 0.42f * ns * t, cx = fsx + (nsx - fsx) * t, dicke = 0.14f * ns;
                if (y >= clip || y < 0 || y >= H) continue;
                spanne(y, (int)(cx - hw), (int)(cx - hw + dicke) + 1, c);
                spanne(y, (int)(cx + hw - dicke), (int)(cx + hw) + 1, c);
            }
        }
        break;
    }
    case T3_SCHNEEBALL: {
        float h = ball_h(d);
        int r = (int)(0.3f * s) + 1, y;
        if (h < 3.5f) for (y = -1; y <= 1; y++) spanne((int)sy + y, (int)(sx - r * (1.2f - h * 0.25f)), (int)(sx + r * (1.2f - h * 0.25f)), P_SEE + 12);
        if (sy - (h + 0.3f) * s < clip) {
            fkreis((int)sx, (int)(sy - (h + 0.3f) * s), r + 1, F_SCHNEE3);
            fkreis((int)sx - r / 4, (int)(sy - (h + 0.3f) * s) - r / 4, r - r / 4, F_WEISS);
        }
        break;
    }
    case T3_HAUFEN: bild_sk(&D_SCHNEEHAUFEN, sx, sy + 1, s / PXE, clip); break;
    case T3_SCHNEEMANN: bild_sk(&D_SCHNEEMANN, sx, sy + 1, s / PXE * 1.05f, clip); break;
    case T3_STERN: bild_sk(&D_STERN, sx, sy - (d->h + 0.05f * sinf(tick_nr * 0.15f + d->z)) * s, s / PXE * 1.2f, clip); break;
    case T3_HERZ: bild_sk(&D_HERZ, sx, sy - (d->h + 0.1f * sinf(tick_nr * 0.1f)) * s, s / PXE * 1.4f, clip); break;
    case T3_PINGUIN: {
        float hopp = ((tick_nr / 10 + (int)d->z) & 3) == 0 ? 0.15f : 0;
        bild_sk(&D_PINGUIN, sx, sy - hopp * s, s / PXE * 1.2f, clip);
        break;
    }
    case T3_TANNE: {
        int h = (int)(2.8f * s);
        if (h < 3) break;
        if (sy - h > clip) break;
        if (h > 300) break;
        {
            int j;
            for (j = 0; j < h; j++) {
                int yy = (int)sy - h + j, ww;
                if (yy < 0 || yy >= clip || yy >= H) continue;
                ww = (int)(j * 0.42f * (0.55f + 0.45f * ((j % (h / 3 + 1)) / (float)(h / 3 + 1))));
                spanne(yy, (int)sx - ww, (int)sx, F_TANNE);
                spanne(yy, (int)sx, (int)sx + ww + 1, F_TANNE2);
                if (j % (h / 3 + 1) < (h / 12 + 1)) spanne(yy, (int)sx - ww, (int)sx + ww + 1, F_WEISS);
            }
            balken(sx - s * 0.06f, sy - s * 0.25f, sx + s * 0.06f, sy, F_HOLZ2, clip);
        }
        break;
    }
    case T3_FAHNE: {
        float t = 0.04f * s + 1;
        int c = ((int)d->z & 1) ? F_ROT : F_BLAU;
        balken(sx - t / 2, sy - 1.3f * s, sx + t / 2, sy, F_HOLZ2, clip);
        balken(sx, sy - 1.3f * s, sx + (d->x < 0 ? 1 : -1) * 0.01f + 0.4f * s, sy - 1.0f * s, c, clip);
        break;
    }
    case T3_ZIEL: {
        float pw = 0.1f * s + 1, l = sx - (BAHN + 0.3f) * s, r = sx + (BAHN + 0.3f) * s, x;
        int k = 0;
        balken(l - pw, sy - 2.4f * s, l, sy, F_ROT, clip);
        balken(r, sy - 2.4f * s, r + pw, sy, F_ROT, clip);
        for (x = l; x < r; x += 0.25f * s, k++) {
            balken(x, sy - 2.4f * s, x + 0.25f * s, sy - 2.15f * s, (k & 1) ? F_WEISS : F_LINIE, clip);
            balken(x, sy - 2.15f * s, x + 0.25f * s, sy - 1.9f * s, (k & 1) ? F_LINIE : F_WEISS, clip);
        }
        if (s > 25) text((int)sx - 16, (int)(sy - 2.4f * s) - 18, "ZIEL", F_GELB, 1);
        break;
    }
    }
}

static void merle3_zeichnen(void)
{
    const Bild *b;
    float sx, sy, s;
    if (unverw && (unverw / 4) & 1) return;
    proj(PZ, spx, 0, &sx, &sy, &s);
    if (sh > 0) {   /* Schatten */
        int r = (int)(0.4f * s), y;
        for (y = -2; y <= 2; y++) spanne((int)sy + y, (int)sx - r + abs(y) * 3, (int)sx + r - abs(y) * 3, (look == 0 || look == 6) ? P_SEE + 9 : look == 4 ? P_SEE + 15 : F_SCHNEE3);
    }
    if (schlitten3()) b = duckt ? &M_H_SCHLITTEN_DUCK : &M_H_SCHLITTEN;
    else if (autsch > 20 || !am_boden) b = &M_H_SPRUNG;
    else if (duckt) b = &M_H_DUCK;
    else b = ((tick_nr / 12) & 1) ? &M_H_LAUF1 : &M_H_LAUF2;
    if (schlitten3() && !am_boden) b = &M_H_SCHLITTEN;
    bild_sk(b, sx + ((look == 0 || look == 4 || look == 6) ? (float)(((tick_nr / 12) & 1) * 2 - 1) : 0), sy - sh * s + 1, s / PXE, H);
}

static void welt3(int mit_merle)
{
    int i, j0 = n3 - 1, merle_da = !mit_merle;
    float frac = fmodf(pos3, SEGL);
    hintergrund3();
    bahn_zeichnen();
    /* von hinten nach vorn */
    for (i = j0; i >= 0; i--) {
        const D3 *d = &d3[i];
        float dd = d->z - pos3;
        int si;
        if (dd > SICHT * SEGL) continue;
        if (dd < 1.0f) break;
        if (!merle_da && dd < PZ) { merle3_zeichnen(); merle_da = 1; }
        si = (int)((dd - 1.0f + frac) / SEGL);
        if (si < 0) si = 0;
        if (si > SICHT) si = SICHT;
        d3_zeichnen(d, (int)seg_clip[si]);
    }
    if (!merle_da) merle3_zeichnen();
    if (turbo > 0 && zustand == Z_SPIEL) {   /* Fahrtwind-Streifen */
        for (i = 0; i < 14; i++) {
            unsigned h = (unsigned)((i + tick_nr / 2) * 2654435761u);
            int y = 30 + (int)((h >> 10) % 150), x = (h >> 20) & 1 ? (int)((h >> 4) % 70) : W - 1 - (int)((h >> 4) % 70);
            int l = 10 + (int)((h >> 14) % 20);
            spanne(y, x - l / 2, x + l / 2, F_WEISS);
        }
    }
}

static void autopilot3(Eingabe *e)
{
    float pz = pos3 + PZ, wert[3] = {0, 0, 0};
    int i, l, beste = spur;
    for (i = 0; i < n3; i++) {
        D3 *d = &d3[i];
        float dist = d->z - pz;
        if (dist < -0.2f) continue;
        if (dist > 14) break;
        l = (int)floorf(d->x + 1.5f);
        if (l < 0 || l > 2) continue;
        if (blockiert3(d->typ) && !d->weg && dist < 9) wert[l] -= 100 - dist;
        if (d->typ == T3_TOR && !d->weg) wert[l] += 30 - dist;
        if (d->typ == T3_STERN && !d->weg && d->h < 0.5f) wert[l] += 2;
        if (d->typ == T3_PFEIL) wert[l] += 6;
        if (quer3(d->typ) && dist < 3.2f) e->runter = 1;
        if (blockiert3(d->typ) && !d->weg && fabsf(d->x - spx) < 0.6f && dist < 1.9f && dist > 0.6f) e->hoch = 1;
    }
    for (l = 0; l < 3; l++) if (wert[l] > wert[beste + 1] + 0.5f) beste = l - 1;
    if (tick_nr & 1) { if (beste < spur) e->links = 1; else if (beste > spur) e->rechts = 1; }
}

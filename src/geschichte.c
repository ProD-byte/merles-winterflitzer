/* Merles Winterflitzer – Erzaehlszenen mit Knopf dem Schneemann (wird in spiel.c eingebunden).
   Knopf ist animiert (atmen, blinzeln, Arme, Hut, Schal) und spricht lippensynchron:
   zu jeder Aufnahme SPRnn.RAW gibt es SPRnn.LIP mit 30 Mundformen pro Sekunde.
   Ohne Aufnahme bewegt sich der Mund nach den Buchstaben des Textes. */


#define LIPMAX 1200
static int g_szene, g_nach, g_satz, g_timer, g_stimme, g_lip_n, g_ende_timer, g_ende_zeit, g_folge = -1, g_folge2 = -1, g_zeit;
static int geschichte_szene(void) { return g_szene; }
static float g_sterne_weg;      /* Vorgeschichte: wie weit die Sterne weggepustet sind (0..1); Finale: wie weit zurueck */
static int g_nw_x;              /* Position des Nordwinds */
static float g_nw_r = 20;       /* Groesse des Nordwinds (er blaest sich auf / schrumpft) */
/* Regie */
static int g_phase, g_pt;       /* 0 Vorspann, 1 Saetze, 2 Nachspann, 3 Ausblenden; Zeit in der Phase */
static float g_cam, g_cam_ziel; /* Kameraschwenk (Pixel) */
static float g_sl_t;            /* Flug des Weihnachtsschlittens: 0..1 Landung, 1..2 Abflug */
static int g_wm_x;              /* Weihnachtsmann zu Fuss (Weltkoordinate), 0 = sitzt im Schlitten */
static int g_geschenk, g_gk_t;  /* 0 nicht da, 1 fliegt, 2 liegt, 3 offen */
static int g_blitz_x, g_blitz_y, g_blitz_t;   /* Lichtblitz vom Feuerwerk */

/* Buehne je Erzaehlszene: Hintergrund und wer mitspielt (x-Position, 0 = nicht da) */
enum { BG_EISSEE, BG_WALD, BG_NACHT, BG_BERG, BG_HOEHLE, BG_BOB, BG_STURM };
typedef struct { int bg, knopf, pino, merle, nordwind, schlitten, vorspann, nachspann, kamera; } Buehne;
#define SZ_BUEHNEN (SZ_SCHLUSS + 1)
static const Buehne BUEHNE[SZ_BUEHNEN] = {
    /* prolog    */ {BG_NACHT, 238, 0, 0, 1, 0, 70, 60, -60},
    /* anfang    */ {BG_EISSEE, 214, 0, 46, 0, 0, 70, 20, -50},
    /* wald      */ {BG_WALD, 214, 0, 46, 0, 1, 60, 20, 50},
    /* hoehle    */ {BG_HOEHLE, 250, 150, 46, 0, 0, 80, 20, -50},
    /* abfahrt   */ {BG_BERG, 214, 0, 46, 0, 1, 60, 20, 50},
    /* bob       */ {BG_BOB, 250, 150, 46, 0, 1, 60, 20, -50},
    /* nacht     */ {BG_NACHT, 214, 0, 46, 0, 0, 60, 20, 50},
    /* nordwind  */ {BG_STURM, 250, 0, 46, 1, 0, 80, 20, -60},
    /* finale    */ {BG_NACHT, 250, 150, 46, 1, 0, 50, 40, 40},
    /* schatz    */ {BG_WALD, 214, 0, 46, 0, 0, 50, 20, -40},
    /* ende      */ {BG_NACHT, 278, 150, 46, 1, 0, 60, 120, -50},
    /* weihnacht */ {BG_NACHT, 278, 100, 30, 1, 0, 300, 340, 90},
    /* maerchen  */ {BG_NACHT, 238, 0, 0, 0, 0, 200, 40, -110},
    /* schluss   */ {BG_NACHT, 278, 150, 46, 1, 0, 40, 330, 0},
};
static int szene_vor_strecke(int n)
{
    static const int sz[7] = {SZ_ANFANG, SZ_WALD, SZ_HOEHLE, SZ_ABFAHRT, SZ_BOB, SZ_NACHT, SZ_NORDWIND};
    return sz[n < 0 ? 0 : n > 6 ? 6 : n];
}
static unsigned char g_lip[LIPMAX];
static int sprecher_mund, sprecher_pegel;      /* aktuelle Mundform 0..5 und Lautstaerke-Schaetzung */

static int satz_suchen(int szene, int ab)
{
    int i;
    for (i = ab; i < SAETZE_N; i++) if (saetze[i].szene == szene) return i;
    return -1;
}
/* einen zufaelligen Satz der Szene (fuer Pinos Anfeuerungen) */
static int satz_zufall(int szene)
{
    int i, n = 0, k;
    for (i = 0; i < SAETZE_N; i++) if (saetze[i].szene == szene) n++;
    if (!n) return -1;
    k = zuf(n);
    for (i = 0; i < SAETZE_N; i++) if (saetze[i].szene == szene && k-- == 0) return i;
    return -1;
}

#define LICHTER 40
static short lichter[LICHTER][4];
static int lichter_n;
static void licht_merken(int x, int y, int r, int art)
{
    if (lichter_n < LICHTER) { lichter[lichter_n][0] = (short)x; lichter[lichter_n][1] = (short)y; lichter[lichter_n][2] = (short)r; lichter[lichter_n][3] = (short)art; lichter_n++; }
}
static void lichter_zeichnen(void)
{
    int i;
    for (i = 0; i < lichter_n; i++) licht(lichter[i][0], lichter[i][1], lichter[i][2], lichter[i][3]);
    lichter_n = 0;
}
static int g_knopf_jubel, g_knopf_hut, g_pino_froh;

/* Mundformen aus dem Text raten (wenn es keine Aufnahme gibt) */
static void lip_aus_text(const char *t)
{
    int n = 0;
    while (*t && n < LIPMAX - 4) {
        int c = zeichen(&t), m, k;
        if (c >= 'a' && c <= 'z') c -= 32;
        switch (c) {
        case 'A': case 0x84: case 0x8E: m = 2; break;
        case 'O': case 'U': case 0x94: case 0x81: case 0x99: case 0x9A: m = 3; break;
        case 'E': case 'I': m = 4; break;
        case 'S': case 'F': case 'Z': case 'C': case 0xE1: m = 5; break;
        case 'M': case 'B': case 'P': m = 0; break;
        case ' ': m = 1; break;
        case '.': case '!': case '?': case ',': case ':': m = 0; break;
        default: m = 1;
        }
        for (k = 0; k < ((c == '.' || c == '!' || c == '?') ? 8 : (c == ',' ? 5 : 3)); k++) g_lip[n++] = (unsigned char)m;
    }
    g_lip_n = n;
}

/* Satz starten: Aufnahme und Mundformen laden */
static void satz_starten(int i)
{
    char name[16];
    FILE *f;
    g_satz = i; g_timer = 0; g_ende_timer = 0;
    sprintf(name, "SPR%02d.LIP", saetze[i].nr);
    g_stimme = stimme_spielen(saetze[i].nr);
    g_lip_n = 0;
    if (g_stimme && (f = fopen(name, "rb")) != NULL) {
        g_lip_n = (int)fread(g_lip, 1, LIPMAX, f);
        fclose(f);
    }
    if (!g_lip_n) lip_aus_text(saetze[i].text);
    /* ohne Aufnahme: Lesezeit fuer Kinder */
    g_ende_zeit = g_stimme ? 0 : g_lip_n * 2 + 100;
    if (saetze[i].nr == 2) {    /* Erinnerung: Sterne wirbeln vorbei */
        int k;
        for (k = 0; k < 40; k++) teilchen(-zuf(200), 10 + zuf(60), 2.5f + zuff() * 2, -zuff() * 0.5f, zuf(3) ? F_GELB : F_WEISS, 200, 1);
    }
}

static int g_look_der_szene(int sz)
{
    static const int pal[7] = {0, 1, 2, 3, 0, 5, 2};
    return pal[BUEHNE[sz >= SZ_BUEHNEN ? 0 : sz].bg];
}

static void geschichte_start(int szene, int nach)
{
    const Buehne *b = &BUEHNE[szene];
    g_szene = szene; g_nach = nach; g_zeit = 0;
    g_sterne_weg = 0;
    g_nw_x = (szene == SZ_PROLOG || szene == SZ_NORDWIND) ? 380 : szene == SZ_WEIHNACHT ? -120 : szene == SZ_SCHLUSS ? 205 : 150;
    g_nw_r = 20;
    licht_staerke = (szene == SZ_PROLOG || szene == SZ_ENDE || szene == SZ_NACHT || szene == SZ_WEIHNACHT
                     || szene == SZ_MAERCHEN || szene == SZ_SCHLUSS) ? 1.0f : 0.0f;
    paletten_strecke(g_look_der_szene(szene));
    wechsel(Z_GESCHICHTE);
    g_phase = 0; g_pt = 0; g_timer = 0; g_ende_timer = 0;
    g_cam = (float)b->kamera; g_cam_ziel = 0;
    g_sl_t = 0; g_wm_x = 0; g_geschenk = 0; g_gk_t = 0; g_blitz_t = 0;
    pal_hell = 0;
    sprecher_mund = 0; sprecher_pegel = 0;
    g_satz = satz_suchen(szene, 0);
}

/* mehrere Szenen hintereinander, danach wie 'nach' */
static void geschichte_kette(int szene, int folge, int nach)
{
    geschichte_start(szene, nach);
    g_folge = folge; g_folge2 = -1;
}
static void geschichte_kette3(int szene, int folge, int folge2, int nach)
{
    geschichte_start(szene, nach);
    g_folge = folge; g_folge2 = folge2;
}

/* Huetten: Pino spricht einen Satz (ohne eigene Szene) */
static int pino_satz = -1, pino_timer;
static void pino_sagt(int szene)
{
    int i = satz_suchen(szene, 0);
    pino_satz = -1;
    if (i < 0) return;
    pino_satz = i; pino_timer = 0;
    g_stimme = stimme_spielen(saetze[i].nr);
    g_lip_n = 0;
    if (g_stimme) {
        char name[16];
        FILE *f;
        sprintf(name, "SPR%02d.LIP", saetze[i].nr);
        if ((f = fopen(name, "rb")) != NULL) { g_lip_n = (int)fread(g_lip, 1, LIPMAX, f); fclose(f); }
    }
    if (!g_lip_n) lip_aus_text(saetze[i].text);
    g_ende_zeit = g_stimme ? 0 : g_lip_n * 2 + 60;
}
/* kurze Sprueche (richtig/falsch) nur, wenn es eine Aufnahme gibt */
static void pino_kurz(int szene)
{
    int i = satz_suchen(szene, 0);
    if (i >= 0 && stimme_spielen(saetze[i].nr)) {
        char name[16];
        FILE *f;
        sprintf(name, "SPR%02d.LIP", saetze[i].nr);
        g_lip_n = 0;
        if ((f = fopen(name, "rb")) != NULL) { g_lip_n = (int)fread(g_lip, 1, LIPMAX, f); fclose(f); }
        g_stimme = 1; pino_satz = -2; pino_timer = 0;
    }
}

/* Mundform zum jetzigen Zeitpunkt; gibt 0 zurueck, wenn der Satz zu Ende ist */
static int mund_jetzt(int timer, int *mund)
{
    int bild;
    if (g_stimme) {
        long p = stimme_pos();
        if (p < 0) { *mund = 0; return 0; }
        bild = (int)(p * 30 / RATE);
    } else {
        bild = timer / 2;
        if (timer >= g_ende_zeit) { *mund = 0; return 0; }
    }
    *mund = bild < g_lip_n ? g_lip[bild] : 0;
    return 1;
}


/* ---------- Pino feuert Merle waehrend der Fahrt an (kleines Bild oben links) ---------- */
static int ruf_satz = -1, ruf_timer, ruf_ende, ruf_pause, ruf_halb, ruf_fast, ruf_start, ruf_autsch_alt, ruf_sterne;
static void ruf_reset(void)
{
    ruf_satz = -1; ruf_pause = 0; ruf_halb = ruf_fast = ruf_start = 0; ruf_sterne = 0; ruf_autsch_alt = 0;
}
static void pino_ruft(int szene, int wichtig)
{
    int i;
    if (ruf_satz >= 0 || (ruf_pause > 0 && !wichtig)) return;
    i = satz_zufall(szene);
    if (i < 0) return;
    ruf_satz = i; ruf_timer = 0; ruf_ende = 0;
    g_stimme = stimme_spielen(saetze[i].nr);
    g_lip_n = 0;
    if (g_stimme) {
        char name[16];
        FILE *f;
        sprintf(name, "SPR%02d.LIP", saetze[i].nr);
        if ((f = fopen(name, "rb")) != NULL) { g_lip_n = (int)fread(g_lip, 1, LIPMAX, f); fclose(f); }
    }
    if (!g_lip_n) lip_aus_text(saetze[i].text);
    g_ende_zeit = g_stimme ? 0 : g_lip_n * 2 + 40;
    ruf_pause = 1000;
}
/* waehrend der Fahrt: wann Pino etwas sagt */
static void ruf_regie(void)
{
    float f = ART3D[strecke] ? fahrt_fortschritt() : (kam + MX) / (float)LAENGE;
    if (!ruf_start && ztimer > 50) { ruf_start = 1; pino_ruft(SZ_MUT_START, 1); }
    if (autsch > ruf_autsch_alt + 5 && herzen > 0) pino_ruft(SZ_MUT_AUTSCH, 0);
    ruf_autsch_alt = autsch;
    if (!ruf_halb && f > 0.5f) { ruf_halb = 1; pino_ruft(SZ_MUT_HAELFTE, 1); }
    if (!ruf_fast && f > 0.85f) { ruf_fast = 1; pino_ruft(SZ_MUT_FAST, 1); }
    if (sterne - sterne_start >= ruf_sterne + 14) { ruf_sterne = sterne - sterne_start; pino_ruft(SZ_MUT_SUPER, 0); }
}
static void ruf_tick(void)
{
    int m;
    if (ruf_pause > 0) ruf_pause--;
    if (ruf_satz < 0) return;
    ruf_timer++;
    if (mund_jetzt(ruf_timer, &m)) sprecher_mund = m;
    else { sprecher_mund = 0; if (++ruf_ende > 45) ruf_satz = -1; }
}
static void ruf_zeichnen(void)
{
    char zeile[3][40];
    const char *s, *wort;
    int n = 0, len = 0, i, off, bx, bw;
    if (ruf_satz < 0) return;
    off = ruf_timer < 12 ? (12 - ruf_timer) * 7 : ruf_ende > 33 ? (ruf_ende - 33) * 7 : 0;
    /* Bild mit Pino */
    bx = 4 - off;
    rechteck(bx + 2, 18, 50, 42, F_LINIE);
    rechteck(bx, 16, 50, 42, F_WEISS);
    rechteck(bx + 2, 18, 46, 38, P_HIMMEL + 40);
    rechteck(bx + 2, 48, 46, 8, F_SCHNEE2);
    g_pino_froh = 0;
    pino_buehne(bx + 25, 54, ruf_ende == 0, sprecher_mund);
    /* Text daneben */
    s = saetze[ruf_satz].text; zeile[0][0] = 0;
    while (*s && n < 3) {
        int wl = 0, wb = 0;
        const char *p;
        while (*s == ' ') s++;
        wort = s;
        while (*s && *s != ' ') { s++; wb++; }
        for (p = wort; p < s;) { zeichen(&p); wl++; }
        if (len + (len ? 1 : 0) + wl > 31) { n++; if (n >= 3) break; zeile[n][0] = 0; len = 0; }
        if (len) { strcat(zeile[n], " "); len++; }
        strncat(zeile[n], wort, (size_t)wb);
        len += wl;
    }
    if (n < 3 && zeile[n][0]) n++;
    bw = 262;
    rechteck(56 - off + 2, 18, bw, n * 12 + 6, F_LINIE);
    rechteck(56 - off, 16, bw, n * 12 + 6, F_WEISS);
    for (i = 0; i < 4; i++) rechteck(56 - off - 1 - i, 24 + i, 1 + i, 1, F_WEISS);
    for (i = 0; i < n; i++) text_roh(60 - off, 19 + i * 12, zeile[i], F_LINIE, 1);
}

static void geschichte_weiter(void);
/* Flugbahn des Weihnachtsschlittens: t 0..1 Landung (von rechts oben), 1..2 Abflug (nach links oben) */
static void schlitten_bahn(float t, int *x, int *y, int *k)
{
    float u, a, b, c, d;
    if (t <= 1) {
        u = t;
        a = (1 - u) * (1 - u) * (1 - u); b = 3 * u * (1 - u) * (1 - u); c = 3 * u * u * (1 - u); d = u * u * u;
        *x = (int)(a * 400 + b * 170 + c * 40 + d * 112);
        *y = (int)(a * 6 + b * -24 + c * 70 + d * 120);
        *k = 6 + (int)(6 * u);
    } else {
        u = t - 1;
        a = (1 - u) * (1 - u) * (1 - u); b = 3 * u * (1 - u) * (1 - u); c = 3 * u * u * (1 - u); d = u * u * u;
        *x = (int)(a * 112 + b * 40 + c * 120 + d * 400);
        *y = (int)(a * 120 + b * 80 + c * -10 + d * -30);
        *k = 12 - (int)(7 * u);
    }
}
static void feuerwerk(void)
{
    static const int cs[] = {F_GELB, F_JACKEP, F_TUERKIS, F_GRUEN, F_ORANGE, F_LILA};
    int k, fx = 40 + zuf(240), fy = 20 + zuf(50), c = cs[zuf(6)];
    for (k = 0; k < 30; k++) { float a = k * 0.2094f, v = 1.2f + zuff() * 0.6f; teilchen(fx, fy, cosf(a) * v, sinf(a) * v, c, 45 + zuf(20), 3); }
    g_blitz_x = fx; g_blitz_y = fy; g_blitz_t = 14;
    ton(T_STERN);
}
static int geschichte_tick(const Eingabe *e)
{
    int m, nr = (g_satz >= 0 && g_phase == 1) ? saetze[g_satz].nr : 0;
    const Buehne *b = &BUEHNE[g_szene];
    g_timer++; g_zeit++; g_pt++;
    if (g_blitz_t > 0) g_blitz_t--;
    /* Ueberblendung */
    if (g_phase == 3) {
        pal_hell = 64 - g_pt * 4;
        if (pal_hell <= 0) { pal_hell = 0; geschichte_weiter(); }
        return 1;
    }
    pal_hell = g_zeit * 3 > 64 ? 64 : g_zeit * 3;
    /* Kamera: langsam zum Sprecher schwenken */
    {
        int wer = (g_phase == 1 && g_satz >= 0) ? saetze[g_satz].wer : -1;
        float z = 0;
        if (wer == 0) z = (b->knopf - 160) * 0.12f;
        else if (wer == 1 && b->pino) z = (b->pino - 160) * 0.12f;
        else if (wer == 2) z = (g_nw_x - 160) * 0.08f;
        else if (wer == 3) z = (g_wm_x ? g_wm_x - 160 : 0) * 0.12f;
        g_cam_ziel = z;
        g_cam += (g_cam_ziel - g_cam) * (g_phase == 0 ? 0.025f : 0.02f);
    }
    /* ---- Regie: was in der Szene passiert ---- */
    if (b->nordwind) {
        int ziel = g_szene == SZ_WEIHNACHT ? (g_phase == 0 ? -120 : 72) : g_szene == SZ_SCHLUSS ? 205 + (int)(20 * sinf(g_zeit * 0.02f))
                 : g_szene == SZ_ENDE ? 150 + (int)(40 * sinf(g_zeit * 0.02f)) : 150;
        float rz = 20;
        if (g_szene == SZ_WEIHNACHT && g_phase == 2 && g_pt > 70) ziel = 420;   /* pustet den Schlitten an */
        g_nw_x += (ziel - g_nw_x) / 14;
        if (g_szene == SZ_FINALE && (nr == 28 || nr == 29)) rz = 15;            /* gibt kleinlaut auf */
        if ((g_szene == SZ_PROLOG && nr == 18) || g_szene == SZ_NORDWIND) rz = 22 + 2 * sinf(g_zeit * 0.2f);
        g_nw_r += (rz - g_nw_r) * 0.06f;
    }
    if (g_szene == SZ_PROLOG && (nr == 19 || nr == 37 || (nr == 18 && g_timer > 90) || g_phase == 2) && g_sterne_weg < 1) {
        g_sterne_weg += 0.006f;
        if (g_zeit % 14 == 0) ton(T_BREMS);
    }
    if (g_szene == SZ_PROLOG) licht_staerke = 1.0f - g_sterne_weg;
    if (g_szene == SZ_FINALE && (nr == 31 || g_phase == 2) && g_sterne_weg < 1 && (g_phase == 2 || g_timer > 30)) {
        g_sterne_weg += 0.007f;
        licht_staerke = g_sterne_weg;
        if (g_zeit % 4 == 0) glitzer(40 + zuf(240), 40 + zuf(60), 2);
    }
    if (g_szene == SZ_FINALE && nr != 31 && g_phase != 2 && g_sterne_weg > 0) licht_staerke = 1;
    if ((g_szene == SZ_ENDE || g_szene == SZ_SCHLUSS || (g_szene == SZ_WEIHNACHT && g_phase == 2)) && g_zeit % 45 == 0) feuerwerk();
    if (g_szene == SZ_ENDE && g_zeit % 70 == 10) konfetti(12);
    if (g_szene == SZ_NORDWIND && g_zeit % 55 == 20 && !(g_phase == 1 && g_satz >= 0 && saetze[g_satz].wer == 2 && g_ende_timer == 0)) {
        int k;   /* Schneeball fliegt vom Nordwind herunter */
        for (k = 0; k < 6; k++) teilchen(g_nw_x - (int)g_cam - 30 + zuf(6), 50 + zuf(6), -1.2f - zuff() * 0.6f, -0.6f - zuff(), F_WEISS, 70, 2);
    }
    /* Merle kommt hereingeflitzt: Eisspritzer */
    if (b->merle && g_zeit < 60 && g_zeit % 3 == 0)
        teilchen(b->merle - 90 + g_zeit * 3 / 2 - (int)g_cam + 10, 148, -1 - zuff(), -0.8f - zuff(), F_WEISS, 20, 0);
    /* Weihnachtsmann: Landung, Geschenk, Abflug */
    if (g_szene == SZ_WEIHNACHT) {
        if (g_phase == 0) {
            g_sl_t = g_pt / 230.0f; if (g_sl_t > 1) g_sl_t = 1;
            if (g_pt < 230 && g_pt % 16 == 0) ton(((g_pt / 16) & 1) ? T_SCHELLEN2 : T_SCHELLEN1);
            if (g_pt < 230 && g_pt % 2 == 0) { int x, y, k; schlitten_bahn(g_sl_t, &x, &y, &k); teilchen(x - (int)g_cam + 20 * k / 20, y - 8 * k / 20, 0.4f, 0.2f, zuf(3) ? F_GELB : F_WEISS, 40, 3); }
            if (g_pt == 230) { glitzer(112 - (int)g_cam, 120, 16); ton(T_HERZ); }
            if (g_pt > 235) { g_wm_x = 118 + (g_pt - 235) * 42 / 60; if (g_wm_x > 160) g_wm_x = 160; }
        } else if (g_phase == 1) {
            g_wm_x = 160;
            if (nr >= 40 && g_geschenk < 2) g_geschenk = 2;
            if (nr >= 41 && g_geschenk < 3) { g_geschenk = 3; g_gk_t = 0; }
            if (nr == 39 && g_timer > 120 && g_geschenk == 0) { g_geschenk = 1; g_gk_t = 0; ton(T_SPRUNG); }
            if (nr == 40 && g_timer > 90 && g_geschenk == 2) { g_geschenk = 3; g_gk_t = 0; ton(T_TRUHE); glitzer(70 - (int)g_cam, 140, 24); }
        } else if (g_phase == 2) {
            if (g_pt < 50) g_wm_x = 160 - g_pt * 42 / 50;
            else g_wm_x = 0;
            if (g_pt > 60) { g_sl_t = 1 + (g_pt - 60) / 240.0f; if (g_sl_t > 2) g_sl_t = 2; }
            if (g_pt > 60 && g_pt < 300 && g_pt % 16 == 0) ton(((g_pt / 16) & 1) ? T_SCHELLEN2 : T_SCHELLEN1);
            if (g_pt > 60 && g_pt % 2 == 0 && g_sl_t < 2) { int x, y, k; schlitten_bahn(g_sl_t, &x, &y, &k); teilchen(x - (int)g_cam + 20 * k / 20, y - 8 * k / 20, -0.4f, 0.2f, zuf(3) ? F_GELB : F_WEISS, 40, 3); }
        }
        if (g_geschenk == 1 && ++g_gk_t >= 50) { g_geschenk = 2; ton(T_KLICK); }
        if (g_geschenk == 3) { g_gk_t++; if (g_gk_t % 6 == 0 && g_gk_t < 200) glitzer(70 - (int)g_cam, 110 - (g_gk_t < 60 ? g_gk_t / 2 : 30), 2); }
    }
    if (g_szene == SZ_NACHT && nr == 44 && g_timer % 16 == 0 && g_timer < 300) ton(((g_timer / 16) & 1) ? T_SCHELLEN2 : T_SCHELLEN1);
    if (g_szene == SZ_SCHLUSS && g_zeit % 16 == 0 && g_zeit > 60 && g_zeit < 330) ton(((g_zeit / 16) & 1) ? T_SCHELLEN2 : T_SCHELLEN1);

    if (gedrueckt(e->zurueck, alt.zurueck)) { stimme_stop(); g_folge = g_folge2 = -1; g_phase = 3; g_pt = 0; return 1; }
    /* ---- Ablauf ---- */
    if (g_phase == 0) {
        if (g_pt >= b->vorspann || (gedrueckt(e->ok, alt.ok) && g_zeit > 15)) {
            if (g_szene == SZ_WEIHNACHT) { g_sl_t = 1; g_wm_x = 160; }
            g_phase = 1; g_pt = 0;
            if (g_satz >= 0) satz_starten(g_satz); else { g_phase = 2; }
        }
        return 1;
    }
    if (g_phase == 2) {
        if (g_pt >= b->nachspann || (gedrueckt(e->ok, alt.ok) && g_pt > 15)) { g_phase = 3; g_pt = 0; }
        return 1;
    }
    if (mund_jetzt(g_timer, &m)) {
        sprecher_mund = m;
        sprecher_pegel = m == 0 ? 0 : (m == 2 ? 3 : m == 1 ? 1 : 2);
    } else {
        sprecher_mund = 0; sprecher_pegel = 0;
        g_ende_timer++;
    }
    if ((gedrueckt(e->ok, alt.ok) && g_timer > 15) || g_ende_timer > 35) {
        int n = satz_suchen(g_szene, g_satz + 1);
        stimme_stop();
        if (n < 0) { g_phase = 2; g_pt = 0; sprecher_mund = 0; return 1; }
        satz_starten(n);
    }
    return 1;
}

/* ---------- Knopf zeichnen ---------- */
static void ellipse(int cx, int cy, int rx, int ry, int c)
{
    int x, y;
    if (rx < 1) rx = 1;
    if (ry < 1) ry = 1;
    for (y = -ry; y <= ry; y++)
        for (x = -rx; x <= rx; x++)
            if (x * x * ry * ry + y * y * rx * rx <= rx * rx * ry * ry) px(cx + x, cy + y, c);
}
/* schneller gefuellter Kreis: ganze Zeilen mit memset */
static void fkreis(int cx, int cy, int r, int c)
{
    int y, w, x0, x1, rr = r * r + r;
    for (y = -r; y <= r; y++) {
        int yy = cy + y;
        if ((unsigned)yy >= H) continue;
        w = 0;
        while ((w + 1) * (w + 1) + y * y <= rr) w++;
        x0 = cx - w; x1 = cx + w;
        if (x0 < 0) x0 = 0;
        if (x1 > W - 1) x1 = W - 1;
        if (x1 >= x0) memset(fb + yy * W + x0, c, (size_t)(x1 - x0 + 1));
    }
}
static void schneekugel(int cx, int cy, int r)
{
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, F_SCHNEE3);
    fkreis(cx - 2, cy - 2, r - 2, F_SCHNEE2);
    fkreis(cx - 4, cy - 4, r - 6, F_WEISS);
}
/* gefuellte Ellipse mit Rand (sauber auch bei kleinen Groessen) */
static void oval(int cx, int cy, int rx, int ry, int rand, int innen)
{
    int x, y, ix = rx - 1, iy = ry - 1;
    long a = (long)rx * rx * ry * ry, ai = (long)ix * ix * iy * iy;
    for (y = -ry; y <= ry; y++)
        for (x = -rx; x <= rx; x++)
            if ((long)x * x * ry * ry + (long)y * y * rx * rx <= a)
                px(cx + x, cy + y, (ix > 0 && iy > 0 && (long)x * x * iy * iy + (long)y * y * ix * ix <= ai) ? innen : rand);
}
static void mund_zeichnen(int mx, int my, int m)
{
    switch (m) {
    case 0:   /* zu, laechelnd */
        linie(mx - 7, my, mx + 7, my, F_LINIE); linie(mx - 7, my + 1, mx + 7, my + 1, F_LINIE);
        px(mx - 8, my - 1, F_LINIE); px(mx + 8, my - 1, F_LINIE); px(mx - 9, my - 2, F_LINIE); px(mx + 9, my - 2, F_LINIE);
        break;
    case 1: oval(mx, my, 8, 3, F_LINIE, F_MUND); break;                       /* leicht offen */
    case 2: oval(mx, my + 3, 9, 8, F_LINIE, F_MUND); oval(mx, my + 7, 5, 3, F_MUND, F_ROSA); break;   /* A */
    case 3: oval(mx, my + 2, 5, 6, F_LINIE, F_MUND); break;                    /* O / U */
    case 4: oval(mx, my, 11, 4, F_LINIE, F_MUND); rechteck(mx - 8, my - 3, 17, 3, F_WEISS); break;   /* E / I */
    default: oval(mx, my, 9, 3, F_LINIE, F_LINIE); rechteck(mx - 7, my - 1, 15, 3, F_WEISS); break;  /* S / F */
    }
}
static void zweig(int x0, int y0, float w, int l, int c)
{
    int x1 = x0 + (int)(cosf(w) * l), y1 = y0 + (int)(sinf(w) * l);
    int xm = x0 + (int)(cosf(w) * l * 0.7f), ym = y0 + (int)(sinf(w) * l * 0.7f);
    linie(x0, y0, x1, y1, c); linie(x0, y0 + 1, x1, y1 + 1, c);
    linie(xm, ym, xm + (int)(cosf(w - 0.7f) * 7), ym + (int)(sinf(w - 0.7f) * 7), c);
    linie(x1, y1, x1 + (int)(cosf(w + 0.6f) * 6), y1 + (int)(sinf(w + 0.6f) * 6), c);
    linie(x1, y1, x1 + (int)(cosf(w - 0.5f) * 6), y1 + (int)(sinf(w - 0.5f) * 6), c);
}
static void knopf_zeichnen(int cx, int gy, int mund, int pegel, int redet)
{
    float t = tick_nr * 1.0f;
    float atem = sinf(t * 0.05f) * 1.5f;
    int wipp = redet ? (int)(sinf(t * 0.21f) * 1.5f) : 0;
    int hopp = g_knopf_jubel ? (int)fabsf(sinf(t * 0.12f) * 6) : 0;
    int y1 = gy - 30 - hopp, y2 = gy - 70 + (int)atem - hopp, y3 = gy - 104 + (int)(atem * 1.4f) + wipp - hopp;
    int blink = (tick_nr % 190) < 7;
    int hut = (pegel >= 3 ? -2 : 0) - g_knopf_hut;
    float arm = redet ? sinf(t * 0.12f) * 0.35f * (pegel + 1) / 2 : sinf(t * 0.03f) * 0.1f;
    float al = 3.6f - arm, ar = -0.5f + arm * 1.3f;
    int i;
    if (g_knopf_jubel) { al = 4.1f + sinf(t * 0.2f) * 0.35f; ar = -1.0f - sinf(t * 0.2f) * 0.35f; }
    if (g_knopf_hut) ar = -1.3f;          /* lueftet den Hut */
    /* Schatten */
    schatten(cx, gy + 2, 38, 5);
    /* Arme hinter dem Koerper */
    zweig(cx - 22, y2 - 4, al, 34, F_HOLZ2);
    zweig(cx + 22, y2 - 4, ar, 34, F_HOLZ2);
    schneekugel(cx, y1, 31);
    schneekugel(cx, y2, 24);
    /* Knoepfe */
    for (i = 0; i < 3; i++) kreis(cx, y2 - 10 + i * 10, 2, F_LINIE);
    schneekugel(cx, y3, 21);
    /* Schal (flattert) */
    rechteck(cx - 18, y3 + 18, 36, 6, F_JACKEP);
    rechteck(cx - 18, y3 + 18, 36, 1, F_ROSA);
    for (i = 0; i < 18; i++) {
        int fl = (int)(sinf(t * 0.15f + i * 0.4f) * (1 + i / 6));
        rechteck(cx + 10 + i, y3 + 22 + i / 3 + fl, 1, 6, (i / 3) & 1 ? F_JACKEP : F_ROSA);
    }
    /* Augen mit Brauen */
    {
        int ey = y3 - 5, br = pegel >= 3 ? 4 : pegel == 2 ? 3 : 2;
        if (blink) { rechteck(cx - 10, ey, 5, 2, F_LINIE); rechteck(cx + 3, ey, 5, 2, F_LINIE); }
        else {
            rechteck(cx - 10, ey - 3, 5, 7, F_LINIE); rechteck(cx + 3, ey - 3, 5, 7, F_LINIE);
            px(cx - 10, ey - 3, F_SCHNEE2); px(cx - 6, ey - 3, F_SCHNEE2); px(cx - 10, ey + 3, F_SCHNEE2); px(cx - 6, ey + 3, F_SCHNEE2);
            px(cx + 3, ey - 3, F_SCHNEE2); px(cx + 7, ey - 3, F_SCHNEE2); px(cx + 3, ey + 3, F_SCHNEE2); px(cx + 7, ey + 3, F_SCHNEE2);
            rechteck(cx - 9, ey - 2, 2, 2, F_WEISS); rechteck(cx + 4, ey - 2, 2, 2, F_WEISS);
        }
        linie(cx - 11, ey - 4 - br, cx - 5, ey - 5 - br, F_HOLZ2);
        linie(cx + 2, ey - 5 - br, cx + 8, ey - 4 - br, F_HOLZ2);
        px(cx - 13, y3 + 3, F_ROSA); px(cx - 12, y3 + 3, F_ROSA); px(cx + 10, y3 + 3, F_ROSA); px(cx + 11, y3 + 3, F_ROSA);
    }
    /* Karottennase (zeigt zu Merle) */
    for (i = 0; i < 12; i++) vlinie(cx - 2 - i, y3 - 1 + i / 5, y3 + 3 - i / 4, i < 3 ? F_ORANGE : F_KAROTTE);
    /* Mund */
    mund_zeichnen(cx - 1, y3 + 9, mund);
    /* Zylinder */
    rechteck(cx - 18, y3 - 19 + hut, 36, 4, F_LINIE);
    rechteck(cx - 12, y3 - 39 + hut, 24, 20, F_LINIE);
    rechteck(cx - 12, y3 - 25 + hut, 24, 4, F_ROT);
    rechteck(cx - 10, y3 - 37 + hut, 2, 12, F_GRAU2);
}

static void sprechblase(const char *text, int wer, int zipfel_x, int unten)
{
    char zeile[6][44];
    int n = 0, len = 0, i, h, y0 = 6;
    const char *s = text, *wort;
    /* Woerter umbrechen (36 Zeichen) */
    zeile[0][0] = 0;
    while (*s && n < 6) {
        int wl = 0, wb = 0;
        const char *p;
        while (*s == ' ') s++;
        wort = s;
        while (*s && *s != ' ') { s++; wb++; }
        for (p = wort; p < s;) { zeichen(&p); wl++; }
        if (len + (len ? 1 : 0) + wl > 36) { n++; if (n >= 6) break; zeile[n][0] = 0; len = 0; }
        if (len) { strcat(zeile[n], " "); len++; }
        strncat(zeile[n], wort, (size_t)wb);
        len += wl;
    }
    if (zeile[n][0]) n++;
    h = unten ? n * 16 + 6 : n * 16 + 22;
    if (unten) y0 = 197 - h;
    rechteck(8 + 2, y0 + 2, W - 16, h, F_LINIE);
    rechteck(8, y0, W - 16, h, F_WEISS);
    rechteck(8, y0, W - 16, 1, F_LINIE); rechteck(8, y0 + h - 1, W - 16, 1, F_LINIE);
    rechteck(8, y0, 1, h, F_LINIE); rechteck(W - 9, y0, 1, h, F_LINIE);
    if (unten) {    /* Zipfel nach oben zum Sprecher, Namensschild oben links */
        static const char *const namen[5] = {"Knopf", "Pino", "Nordwind", "Weihnachtsmann", "Erzähler"};
        static const int farben[5] = {F_JACKEP, F_ORANGE, F_BLAU, P_ROT + 3, P_GOLD + 3};
        int nb = textbreite(namen[wer], 1) + 8;
        rechteck(14, y0 - 11, nb, 12, F_LINIE);
        rechteck(15, y0 - 10, nb - 2, 11, farben[wer]);
        text_roh(18, y0 - 10, namen[wer], F_WEISS, 1);
        for (i = 0; i < 8; i++) rechteck(zipfel_x - 1 - i, y0 - 8 + i + 1, 2 + 2 * i, 1, F_WEISS);
        linie(zipfel_x - 8, y0, zipfel_x, y0 - 8, F_LINIE);
        linie(zipfel_x + 8, y0, zipfel_x, y0 - 8, F_LINIE);
        for (i = 0; i < n; i++) text_roh(16, y0 + 3 + i * 16, zeile[i], F_LINIE, 1);
        return;
    }
    for (i = 0; i < 8; i++) rechteck(zipfel_x - 8 + i, y0 + h - 1 + i, 16 - 2 * i, 1, F_WEISS);
    linie(zipfel_x - 8, y0 + h - 1, zipfel_x, y0 + h + 7, F_LINIE);
    linie(zipfel_x + 8, y0 + h - 1, zipfel_x, y0 + h + 7, F_LINIE);
    text_roh(16, y0 + 2, wer == 1 ? "Pino:" : wer == 2 ? "Nordwind:" : "Knopf:", F_JACKEP, 1);
    for (i = 0; i < n; i++) text_roh(16, y0 + 18 + i * 16, zeile[i], F_LINIE, 1);
}

/* ---------- der Nordwind: eine Wolke mit Gesicht ---------- */
/* laune: 0 grimmig, 1 traurig, 2 froh; blasen: pustet (Backen dick, Windlinien); mund -1 = zu */
static void nordwind_zeichnen(int cx, int cy, int r, int mund, int laune, int blasen)
{
    static const signed char wolke[8][3] = {{-30, 6, 18}, {-14, -8, 22}, {8, -13, 24}, {28, -1, 20}, {0, 8, 24}, {-22, 15, 14}, {22, 15, 16}, {40, 10, 12}};
    int i, k = r;   /* r = 20 entspricht voller Groesse */
    float t = tick_nr * 0.05f;
    #define SK(v) ((v) * k / 20)
    int wab[8];
    for (i = 0; i < 8; i++) wab[i] = k >= 14 ? (int)(sinf(t * 1.3f + i * 1.7f) * 1.6f) : 0;
    for (i = 0; i < 8; i++) fkreis(cx + SK(wolke[i][0]), cy + SK(wolke[i][1]), SK(wolke[i][2]) + 1 + wab[i], F_GRAU);
    for (i = 0; i < 8; i++) fkreis(cx + SK(wolke[i][0]), cy + SK(wolke[i][1]), SK(wolke[i][2]) + wab[i], F_SCHNEE3);
    for (i = 0; i < 8; i++) fkreis(cx + SK(wolke[i][0]) - SK(3), cy + SK(wolke[i][1]) - SK(4), SK(wolke[i][2]) - SK(5) + wab[i], F_SCHNEE2);
    fkreis(cx - SK(6), cy - SK(10), SK(12), F_WEISS);
    if (k < 14) {   /* klein (am Himmel der 3D-Strecke) */
        rechteck(cx - SK(10), cy - SK(3), 2, 2, F_LINIE); rechteck(cx + SK(6), cy - SK(3), 2, 2, F_LINIE);
        rechteck(cx - SK(3), cy + SK(6), 3, 3, F_MUND);
    } else {
        int ey = cy - SK(3), blink = (tick_nr % 170) < 6;
        /* Augen */
        if (blink) { rechteck(cx - SK(12), ey + 1, SK(5), 2, F_LINIE); rechteck(cx + SK(5), ey + 1, SK(5), 2, F_LINIE); }
        else {
            rechteck(cx - SK(12), ey - SK(3), SK(5), SK(7), F_LINIE); rechteck(cx + SK(5), ey - SK(3), SK(5), SK(7), F_LINIE);
            rechteck(cx - SK(11), ey - SK(2), 2, 2, F_WEISS); rechteck(cx + SK(6), ey - SK(2), 2, 2, F_WEISS);
        }
        /* Brauen zeigen die Laune */
        if (laune == 0) { linie(cx - SK(15), ey - SK(8), cx - SK(6), ey - SK(5), F_GRAU2); linie(cx + SK(3), ey - SK(5), cx + SK(12), ey - SK(8), F_GRAU2);
                          linie(cx - SK(15), ey - SK(7), cx - SK(6), ey - SK(4), F_GRAU2); linie(cx + SK(3), ey - SK(4), cx + SK(12), ey - SK(7), F_GRAU2); }
        else if (laune == 1) { linie(cx - SK(14), ey - SK(5), cx - SK(6), ey - SK(8), F_GRAU2); linie(cx + SK(3), ey - SK(8), cx + SK(11), ey - SK(5), F_GRAU2); }
        else { linie(cx - SK(14), ey - SK(6), cx - SK(10), ey - SK(9), F_GRAU2); linie(cx - SK(10), ey - SK(9), cx - SK(6), ey - SK(6), F_GRAU2);
               linie(cx + SK(3), ey - SK(6), cx + SK(7), ey - SK(9), F_GRAU2); linie(cx + SK(7), ey - SK(9), cx + SK(11), ey - SK(6), F_GRAU2); }
        if (laune == 2) { fkreis(cx - SK(17), cy + SK(5), SK(3), F_ROSA); fkreis(cx + SK(14), cy + SK(5), SK(3), F_ROSA); }
        if (blasen) {   /* dicke Backen und ein kleiner runder Mund */
            fkreis(cx - SK(14), cy + SK(6), SK(6), F_WEISS); fkreis(cx + SK(10), cy + SK(6), SK(6), F_WEISS);
            oval(cx - SK(2), cy + SK(8), SK(4), SK(4), F_LINIE, F_MUND);
        } else if (mund >= 0) {
            static const signed char mf[6][2] = {{9, 1}, {8, 3}, {9, 8}, {5, 6}, {11, 4}, {9, 3}};
            int mx = cx - SK(2), my = cy + SK(9);
            if (mund == 0) {
                if (laune == 1) { linie(mx - SK(7), my + 2, mx, my, F_LINIE); linie(mx, my, mx + SK(7), my + 2, F_LINIE); }
                else { linie(mx - SK(8), my, mx + SK(8), my, F_LINIE); px(mx - SK(9), my - 1, F_LINIE); px(mx + SK(9), my - 1, F_LINIE); }
            } else {
                oval(mx, my + (mund == 2 ? SK(3) : 0), SK(mf[mund][0]), SK(mf[mund][1]), F_LINIE, F_MUND);
                if (mund == 4 || mund == 5) rechteck(mx - SK(7), my - SK(2), SK(15), 2, F_WEISS);
            }
        }
    }
    if (blasen) {   /* Windlinien nach links */
        for (i = 0; i < 5; i++) {
            int ly = cy + SK(2) + (i - 2) * SK(6), off = (int)((tick_nr * 3 + i * 23) % 60);
            int x0 = cx - SK(30) - off * k / 20, l = SK(12 + (i % 3) * 5);
            linie(x0 - l, ly + (int)(2 * sinf(t + i)), x0, ly, F_WEISS);
        }
    }
    #undef SK
}

/* Pino gross mit Schnabel */
static void pino_buehne(int x, int gy, int redet, int mund)
{
    int hopp = g_pino_froh ? -(int)fabsf(sinf(tick_nr * 0.2f) * 8) : redet ? (((tick_nr / 8) & 1) ? -3 : 0) : (((tick_nr / 30) & 1) ? -1 : 0);
    int py0 = gy - 26 + hopp, auf = redet ? (mund == 0 ? 0 : mund == 2 ? 3 : mund == 1 ? 1 : 2) : 0;
    {   /* Fluegel: schlagen beim Reden und vor Freude */
        float a = (redet || g_pino_froh) ? 0.55f + sinf(tick_nr * 0.5f) * 0.55f : 0.0f;
        int k;
        for (k = 0; k < 3; k++) {
            float wl = 1.85f + a, wr = 3.1416f - wl;
            linie(x - 11, py0 + 11 + k, x - 11 + (int)(cosf(wl) * 10), py0 + 11 + k + (int)(sinf(wl) * 10), F_LINIE);
            linie(x + 10, py0 + 11 + k, x + 10 + (int)(cosf(wr) * 10), py0 + 11 + k + (int)(sinf(wr) * 10), F_LINIE);
        }
    }
    bild_gross(&D_PINGUIN, x - 14, py0, 2);
    if (auf) {
        rechteck(x - 3, py0 + 8, 6, 2, F_ORANGE);
        rechteck(x - 3, py0 + 10, 6, auf, F_LINIE);
        rechteck(x - 3, py0 + 10 + auf, 6, 2, F_ORANGE);
    }
}

/* Hoehleneingang im Berg */
static void bg_hoehle(void)
{
    int y, x;
    welt_eissee();
    for (y = 40; y < 132; y++) {   /* Felswand */
        int w = (y - 40) * 2 + 60;
        memset(fb + y * W + (W / 2 - w / 2 < 0 ? 0 : W / 2 - w / 2), F_SCHNEE3, (size_t)(w > W ? W : w));
    }
    for (x = 0; x < 3; x++) fkreis(110 + x * 50, 46 + (x & 1) * 4, 12, F_WEISS);
    for (y = 70; y < 132; y++) {   /* dunkler Eingang mit rundem Bogen */
        int dy = y - 100, w = dy < 0 ? (int)(36 * sqrtf(1.0f - dy * dy / 900.0f)) : 36;
        if (y >= 70) rechteck(W / 2 - w, y, 2 * w, 1, y < 76 ? P_SEE + 15 : F_DUNKEL);
    }
    for (x = 0; x < 8; x++) {      /* Zapfen am Eingang und leuchtende Kristalle */
        int zx = W / 2 - 30 + x * 9, l = 4 + (x * 5) % 9, k;
        for (k = 0; k < l; k++) rechteck(zx - (l - k) / 3, 72 + k, 2 * ((l - k) / 3) + 1, 1, F_EIS1);
    }
    for (x = 0; x < 5; x++) {
        int glanz = ((tick_nr / 7 + x) % 8) == 0;
        int kx = W / 2 - 22 + x * 11, hy = 128 - (x & 1) * 6;
        rechteck(kx, hy - 10, 4, 10, (x & 1) ? F_LILA : F_TUERKIS);
        px(kx + 1, hy - 11, glanz ? F_WEISS : F_EIS1);
        licht_merken(kx + 2, hy - 6, 9 + (glanz ? 4 : 0), L_KALT);
    }
}
/* Bobbahn im Abendrot: Kurve der Bahn im Tal */
static void bg_bob(void)
{
    int y;
    float alt = kam;
    himmel(126);
    fkreis(250, 120, 26, F_ORANGE); fkreis(250, 120, 20, F_GELB);
    licht(250, 118, 80, L_WARM);
    berge(0.08f, 112, 46, F_LILA, F_ROSA, 0.021f, 0.009f);
    berge(0.18f, 122, 24, F_JACKE, F_ROSA, 0.033f, 0.013f);
    baumreihe(0.35f, 126, 19, 12, 9, F_TANNE2, F_DUNKEL, F_ROSA);
    rechteck(0, 126, W, H - 126, F_SCHNEE2);
    for (y = 0; y < 30; y++) {     /* Bahn schlaengelt sich durchs Bild */
        int cx = 160 + (int)(70 * sinf(y * 0.11f + 1)), w = 6 + y;
        int yy = 132 + y * 2;
        rechteck(cx - w - 4, yy, 2 * w + 8, 2, F_ROT);
        rechteck(cx - w, yy, 2 * w, 2, F_EIS1);
        rechteck(cx - w / 2, yy, w, 2, F_WEISS);
    }
    kam = alt;
}

/* ================= neue Figuren und Kulissen ================= */
/* Lichter einsammeln und erst am Ende zeichnen (dann leuchten sie auch auf den Figuren) */
/* Dreieck zeilenweise fuellen (Spitze oben) */
static void dreieck(int cx, int ytop, int ybot, int hw, int c_links, int c_rechts)
{
    int y;
    for (y = ytop; y <= ybot; y++) {
        int w = hw * (y - ytop + 1) / (ybot - ytop + 1);
        if ((unsigned)y >= H) continue;
        rechteck(cx - w, y, w, 1, c_links);
        rechteck(cx, y, w + 1, 1, c_rechts);
    }
}

/* Laterne mit warmem Licht */
static void laterne(int x, int gy)
{
    int fl = (int)(2 * sinf(tick_nr * 0.3f + x)) + ((tick_nr / 5 + x) % 7 == 0 ? 2 : 0);
    rechteck(x - 1, gy - 44, 3, 44, F_LINIE);
    rechteck(x - 4, gy - 2, 9, 3, F_LINIE);
    rechteck(x - 6, gy - 58, 13, 3, F_LINIE);            /* Dach */
    rechteck(x - 4, gy - 61, 9, 3, F_LINIE);
    rechteck(x - 5, gy - 55, 11, 11, F_LINIE);
    rechteck(x - 4, gy - 54, 9, 9, P_FLAMME + 5);
    rechteck(x - 2, gy - 52, 5, 6, P_FLAMME + 7);
    rechteck(x - 1, gy - 54, 1, 9, F_LINIE); rechteck(x - 4, gy - 50, 9, 1, F_LINIE);
    rechteck(x - 6, gy - 61, 13, 2, F_WEISS);           /* Schnee auf dem Dach */
    licht_merken(x, gy - 50, 22 + fl, L_WARM);
}
/* kleines Dorf am anderen Ufer mit erleuchteten Fenstern und Rauch aus den Kaminen */
static void doerfchen(int basis, float par)
{
    static const signed char hs[5][3] = {{-120, 22, 16}, {-60, 18, 13}, {10, 26, 18}, {80, 20, 14}, {150, 24, 17}};
    int i;
    for (i = 0; i < 5; i++) {
        int hx = 160 + hs[i][0] - (int)(g_cam * par), w = hs[i][1], h = hs[i][2], dach = w / 2 + 3;
        int y0 = basis - h;
        if (hx < -40 || hx > W + 40) continue;
        rechteck(hx - w / 2, y0, w, h, F_HOLZ2);
        rechteck(hx - w / 2, y0, 2, h, F_BRAUN);
        dreieck(hx, y0 - dach + 2, y0 + 1, dach, F_SCHNEE2, F_WEISS);
        rechteck(hx + w / 4, y0 - dach / 2 - 4, 3, 7, F_LINIE);                    /* Kamin */
        dampf(hx + w / 4 + 1, y0 - dach / 2 - 6, (int)(tick_nr / 2 + i * 17));
        rechteck(hx - w / 4 - 2, y0 + 4, 4, 4, P_FLAMME + 6);                      /* Fenster */
        rechteck(hx + w / 4 - 2, y0 + 4, 4, 4, ((tick_nr / 90 + i) % 5) ? P_FLAMME + 6 : F_HOLZ);
        rechteck(hx - 2, y0 + h - 6, 4, 6, F_BRAUN);                               /* Tuer */
        licht_merken(hx, y0 + 6, 8, L_WARM);
    }
}
/* geschmueckter Weihnachtsbaum mit Kerzen und Stern */
static void weihnachtsbaum(int cx, int gy, int h)
{
    static const int kugel[5] = {F_ROT, F_GOLD, F_BLAU, F_JACKEP, F_LILA};
    int stufen = 4, s, i, y0 = gy - h;
    rechteck(cx - 4, gy - 10, 9, 10, F_BRAUN);
    rechteck(cx - 2, gy - 10, 3, 10, F_HOLZ2);
    for (s = 0; s < stufen; s++) {
        int top = y0 + s * h / 6, bot = y0 + (s + 2) * h / 5 - 4, hw = 10 + s * h / 9;
        if (bot > gy - 10) bot = gy - 10;
        dreieck(cx, top - 1, bot + 1, hw + 1, P_TANNE, P_TANNE);
        dreieck(cx, top, bot, hw, P_TANNE + 2, P_TANNE + 4);
        for (i = -hw; i <= hw; i += 3) px(cx + i, bot - ((i / 3) & 1), F_WEISS);        /* Schnee auf den Zweigen */
        for (i = 0; i < 4 + s * 2; i++) {                                                /* Kugeln */
            unsigned hsh = (unsigned)((s * 31 + i + 1) * 2654435761u);
            int ky = top + 6 + (int)((hsh >> 9) % (unsigned)(bot - top - 6 > 1 ? bot - top - 6 : 1));
            int kw = hw * (ky - top) / (bot - top + 1) - 3, kx = cx - kw + (int)((hsh >> 19) % (unsigned)(2 * kw + 1 > 1 ? 2 * kw + 1 : 1));
            fkreis(kx, ky, 2, kugel[(hsh >> 5) % 5]);
            px(kx - 1, ky - 1, F_WEISS);
        }
        for (i = 0; i < 3 + s; i++) {                                                    /* Kerzen */
            int kx = cx - hw + 6 + i * (2 * hw - 12) / (2 + s), ky = bot - 3;
            int an = ((tick_nr / 4 + i * 3 + s) % 11) != 0;
            rechteck(kx, ky - 4, 2, 4, F_WEISS);
            if (an) { px(kx, ky - 6, P_FLAMME + 4); px(kx, ky - 5, P_FLAMME + 7); px(kx + 1, ky - 5, P_FLAMME + 2); }
            if (i & 1) licht_merken(kx, ky - 5, an ? 6 : 5, L_WARM);
        }
        /* Lichterkette in Schwuengen */
        for (i = -hw + 2; i < hw - 2; i += 2) {
            int ly = top + (bot - top) / 2 + (int)(3 * sinf(i * 0.25f + s)) + (i + hw) * (bot - top) / (5 * hw);
            px(cx + i, ly, ((i / 2 + tick_nr / 8) % 3) == 0 ? P_GOLD + 7 : P_GOLD + 3);
        }
    }
    bild_gross(&D_STERN, cx - 9, y0 - 14, 2);
    licht_merken(cx, y0 - 5, 18 + (int)(3 * sinf(tick_nr * 0.08f)), L_GOLD);
}
/* Geschenk mit Schleife */
static void geschenk(int x, int gy, int offen, int t)
{
    int w = 22, h = 16, deckel_y = gy - h - 5 - (offen ? (t < 12 ? t * 2 : 24) : 0);
    rechteck(x - w / 2, gy - h, w, h, P_ROT + 4);
    rechteck(x - w / 2, gy - h, 3, h, P_ROT + 2);
    rechteck(x - 2, gy - h, 4, h, P_GOLD + 6);
    /* Deckel */
    rechteck(x - w / 2 - 2, deckel_y, w + 4, 5, P_ROT + 5);
    rechteck(x - 2, deckel_y, 4, 5, P_GOLD + 6);
    oval(x - 5, deckel_y - 2, 5, 3, P_GOLD + 3, P_GOLD + 6);
    oval(x + 5, deckel_y - 2, 5, 3, P_GOLD + 3, P_GOLD + 6);
    if (offen) {   /* heraus steigt ein goldener Stern, der Weihnachtsstern */
        int sy = gy - h - 4 - (t < 60 ? t : 60) - (int)(3 * sinf(t * 0.08f));
        bild_gross(&D_STERN, x - 9, sy - 10, 2);
        licht_merken(x, sy - 5, 16 + (int)(3 * sinf(t * 0.1f)), L_GOLD);
    }
}

/* der Weihnachtsmann (stehend) */
static void weihnachtsmann_zeichnen(int cx, int gy, int mund, int redet, int winkt, int geht, int gibt)
{
    float t = tick_nr;
    int atem = (int)(sinf(t * 0.05f) * 1.2f), wipp = redet ? (int)(sinf(t * 0.25f) * 1.2f) : 0;
    int s1 = geht ? (int)(sinf(t * 0.3f) * 3) : 0, hopp = geht ? (int)fabsf(sinf(t * 0.3f) * 2) : 0;
    int by = gy - 36 + atem / 2 - hopp, ky = gy - 73 + atem + wipp - hopp, y, i;
    int blink = (tick_nr % 160) < 6, lacht = redet && (mund == 2 || mund == 4);
    schatten(cx, gy + 1, 26, 4);
    /* Stiefel und Hose */
    rechteck(cx - 14 + s1, gy - 16 - hopp, 10, 10, P_ROT + 2); rechteck(cx + 4 - s1, gy - 16 - hopp, 10, 10, P_ROT + 2);
    rechteck(cx - 15 + s1, gy - 8, 11, 8, F_LINIE); rechteck(cx + 3 - s1, gy - 8, 11, 8, F_LINIE);
    rechteck(cx - 18 + s1, gy - 3, 6, 3, F_LINIE); rechteck(cx + 12 - s1, gy - 3, 5, 3, F_LINIE);
    rechteck(cx - 13 + s1, gy - 7, 3, 1, F_GRAU2); rechteck(cx + 5 - s1, gy - 7, 3, 1, F_GRAU2);
    rechteck(cx - 16 + s1, gy - 10, 13, 3, F_WEISS); rechteck(cx + 3 - s1, gy - 10, 13, 3, F_WEISS);
    /* Arm hinten (Gabe-Arm links) */
    {
        int sx = cx - 19, sy = by - 14, hx = gibt ? cx - 40 : cx - 30, hy = gibt ? by - 8 : by + 8;
        for (i = 0; i <= 8; i++) fkreis(sx + (hx - sx) * i / 8, sy + (hy - sy) * i / 8, 5, i < 2 ? P_ROT + 2 : P_ROT + 3);
        fkreis(hx, hy, 6, F_WEISS); fkreis(hx - 2, hy + 1, 4, F_LINIE);
    }
    /* Mantel */
    for (y = 0; y < 14; y++) rechteck(cx - 23 - y / 3, by + 8 + y, 46 + 2 * (y / 3), 1, y < 1 ? P_ROT + 1 : P_ROT + 3);
    fkreis(cx, by, 25, P_ROT + 1);
    fkreis(cx, by, 24, P_ROT + 3);
    fkreis(cx - 4, by - 4, 18, P_ROT + 4);
    fkreis(cx - 9, by - 10, 8, P_ROT + 5);
    fkreis(cx - 11, by - 12, 3, P_ROT + 7);
    for (i = -27; i <= 27; i += 3) fkreis(cx + i, by + 22 + ((i / 3) & 1), 3, F_WEISS);      /* Pelzsaum */
    for (i = -27; i <= 27; i += 6) px(cx + i, by + 24, F_SCHNEE2);
    rechteck(cx - 3, by - 22, 7, 44, F_WEISS);                                                  /* Pelz vorne */
    for (i = 0; i < 44; i += 4) px(cx + 2, by - 22 + i, F_SCHNEE2);
    rechteck(cx - 25, by + 3, 50, 6, F_LINIE);                                                  /* Guertel */
    rechteck(cx - 6, by + 1, 12, 10, P_GOLD + 6); rechteck(cx - 4, by + 3, 8, 6, F_LINIE); rechteck(cx - 5, by + 2, 3, 1, P_GOLD + 7);
    /* Arm vorne (winkt) */
    {
        float w = winkt ? -2.2f + sinf(t * 0.22f) * 0.45f : 1.25f;
        int sx = cx + 19, sy = by - 14, hx = sx + (int)(cosf(w) * 22), hy = sy + (int)(sinf(w) * 22);
        for (i = 0; i <= 8; i++) fkreis(sx + (hx - sx) * i / 8, sy + (hy - sy) * i / 8, 5, i < 3 ? P_ROT + 4 : P_ROT + 3);
        fkreis(hx, hy, 6, F_WEISS); fkreis(hx + (int)(cosf(w) * 3), hy + (int)(sinf(w) * 3), 4, F_LINIE);
    }
    /* Kopf */
    fkreis(cx, ky, 13, P_HAUT + 0);
    fkreis(cx, ky, 12, P_HAUT + 1);
    fkreis(cx - 3, ky - 3, 8, P_HAUT + 2);
    fkreis(cx - 8, ky + 3, 3, F_WANGE); fkreis(cx + 8, ky + 3, 3, F_WANGE);
    /* Bart */
    {
        static const signed char bart[7][3] = {{-11, 9, 8}, {11, 9, 8}, {0, 13, 11}, {-7, 20, 8}, {7, 20, 8}, {0, 25, 7}, {0, 30, 4}};
        for (i = 0; i < 7; i++) fkreis(cx + bart[i][0], ky + bart[i][1], bart[i][2] + 1, F_SCHNEE3);
        for (i = 0; i < 7; i++) fkreis(cx + bart[i][0], ky + bart[i][1], bart[i][2], F_WEISS);
        for (i = 0; i < 9; i++) px(cx - 10 + i * 3, ky + 14 + (i & 1) * 6, F_SCHNEE2);
        for (i = 0; i < 6; i++) px(cx - 6 + i * 3, ky + 24 + (i & 1) * 3, F_SCHNEE2);
    }
    /* Mund im Bart */
    if (mund > 0) {
        static const signed char mf[6][2] = {{5, 1}, {5, 2}, {6, 5}, {4, 4}, {7, 3}, {6, 2}};
        oval(cx, ky + 11, mf[mund][0], mf[mund][1], F_LINIE, F_MUND);
    } else rechteck(cx - 4, ky + 10, 9, 2, F_MUND);
    /* Schnurrbart */
    oval(cx - 6, ky + 7, 7, 3, F_SCHNEE3, F_WEISS); oval(cx + 6, ky + 7, 7, 3, F_SCHNEE3, F_WEISS);
    /* Nase */
    fkreis(cx, ky + 3, 3, F_WANGE); px(cx - 1, ky + 2, F_WEISS);
    /* Augen und buschige Brauen */
    if (blink || lacht) { linie(cx - 7, ky - 2, cx - 3, ky - 4, F_LINIE); linie(cx - 3, ky - 4, cx - 1, ky - 2, F_LINIE);
                          linie(cx + 1, ky - 2, cx + 3, ky - 4, F_LINIE); linie(cx + 3, ky - 4, cx + 7, ky - 2, F_LINIE); }
    else { rechteck(cx - 6, ky - 4, 3, 4, F_LINIE); rechteck(cx + 3, ky - 4, 3, 4, F_LINIE); px(cx - 6, ky - 4, F_WEISS); px(cx + 3, ky - 4, F_WEISS); }
    rechteck(cx - 9, ky - 8 - (redet ? (tick_nr / 12) & 1 : 0), 7, 3, F_WEISS); rechteck(cx + 2, ky - 8 - (redet ? (tick_nr / 12) & 1 : 0), 7, 3, F_WEISS);
    /* Muetze */
    {
        int tipx = cx + 22 + (int)(3 * sinf(t * 0.07f)), tipy = ky - 26 + (int)(2 * sinf(t * 0.09f));
        for (y = ky - 30; y <= ky - 9; y++) {
            float f = (float)(y - (ky - 30)) / 21.0f;
            int xl = (int)(tipx + (cx - 13 - tipx) * f), xr = (int)(tipx + (cx + 13 - tipx) * f);
            if (y < tipy) continue;
            if (xl > xr) { int z = xl; xl = xr; xr = z; }
            rechteck(xl, y, xr - xl + 1, 1, P_ROT + 4);
            px(xl, y, P_ROT + 2);
            if (xr - xl > 6) rechteck(xl + 2, y, 3, 1, P_ROT + 6);
        }
        rechteck(cx - 15, ky - 13, 30, 6, F_WEISS);
        for (i = 0; i < 10; i++) px(cx - 14 + i * 3, ky - 12 + (i & 1) * 3, F_SCHNEE2);
        fkreis(tipx + 2, tipy, 5, F_SCHNEE3); fkreis(tipx + 1, tipy - 1, 4, F_WEISS);
    }
}
/* Mini-Weihnachtsmann im Schlitten */
static void wm_mini(int x, int y, int k, int sil)
{
    #define SK(v) ((v) * k / 20)
    fkreis(x, y, SK(10), sil ? F_LINIE : P_ROT + 3);
    if (!sil) fkreis(x - SK(3), y - SK(3), SK(5), P_ROT + 5);
    fkreis(x, y - SK(13), SK(6), sil ? F_LINIE : P_HAUT + 1);
    fkreis(x - SK(1), y - SK(8), SK(6), sil ? F_LINIE : F_WEISS);
    dreieck(x + SK(3), y - SK(28), y - SK(18), SK(7), sil ? F_LINIE : P_ROT + 4, sil ? F_LINIE : P_ROT + 3);
    rechteck(x - SK(7), y - SK(19), SK(15), SK(3) + 1, sil ? F_LINIE : F_WEISS);
    fkreis(x + SK(4), y - SK(29), SK(3), sil ? F_LINIE : F_WEISS);
    if (!sil) { px(x - SK(3), y - SK(14), F_LINIE); px(x + SK(2), y - SK(14), F_LINIE); }
    #undef SK
}
/* ein Rentier (schaut nach links), rudolph = rote leuchtende Nase */
static void rentier(int x, int y, int k, int phase, int rudolph, int sil)
{
    #define SK(v) ((v) * k / 20)
    int i, c1 = sil ? F_LINIE : P_REH + 3, c2 = sil ? F_LINIE : P_REH + 5, c0 = sil ? F_LINIE : P_REH + 1;
    float t = phase * 0.3f;
    for (i = 0; i < 4; i++) {        /* Beine im Galopp */
        float a = sinf(t + (i & 1) * 2.4f + (i / 2) * 0.6f) * 0.7f;
        int lx = x - SK(8) + i * SK(5), ly = y + SK(3);
        linie(lx, ly, lx + (int)(sinf(a) * SK(9)), ly + (int)(cosf(a) * SK(9)), c0);
        linie(lx + 1, ly, lx + 1 + (int)(sinf(a) * SK(9)), ly + (int)(cosf(a) * SK(9)), c0);
    }
    oval(x, y, SK(12), SK(6), c0, c1);
    if (!sil) oval(x + SK(1), y + SK(2), SK(8), SK(3), c1, c2);
    fkreis(x + SK(12), y - SK(3), SK(3), sil ? F_LINIE : F_WEISS);                          /* Schwanz */
    for (i = 0; i < SK(8); i++) rechteck(x - SK(10) - i / 2, y - SK(4) - i, SK(5), 1, c1);  /* Hals */
    oval(x - SK(17), y - SK(13), SK(5), SK(4), c0, c1);                                     /* Kopf */
    oval(x - SK(21), y - SK(11), SK(3), SK(2), c0, c2);
    if (!sil) px(x - SK(17), y - SK(15), F_LINIE);
    /* Geweih */
    linie(x - SK(15), y - SK(16), x - SK(12), y - SK(26), c0); linie(x - SK(12), y - SK(26), x - SK(8), y - SK(29), c0);
    linie(x - SK(13), y - SK(22), x - SK(17), y - SK(26), c0);
    linie(x - SK(18), y - SK(16), x - SK(20), y - SK(25), c0); linie(x - SK(20), y - SK(25), x - SK(24), y - SK(28), c0);
    /* Nase */
    if (rudolph) {
        fkreis(x - SK(24), y - SK(11), SK(2) + 1, sil ? P_ROT + 6 : P_ROT + 6);
        licht_merken(x - SK(24), y - SK(11), SK(8) + 3 + (int)(sinf(phase * 0.2f)), L_ROT);
    } else px(x - SK(24), y - SK(11), F_LINIE);
    /* Geschirr mit Gloeckchen */
    if (!sil) { rechteck(x - SK(8), y - SK(4), 2, SK(8), P_ROT + 5); fkreis(x - SK(7), y + SK(4), 1, P_GOLD + 7); }
    #undef SK
}
/* Weihnachtsschlitten mit drei Rentieren (fliegt nach links); sil = Schattenriss vor dem Mond */
static void schlitten_zeichnen(int x, int y, int k, int mit_wm, int sil)
{
    #define SK(v) ((v) * k / 20)
    int i, ph = (int)tick_nr;
    /* Zuegel */
    for (i = 0; i < 3; i++) {
        int rx = x - SK(46) - i * SK(30), ry = y - SK(14) + (int)(SK(2) * sinf(ph * 0.3f + i));
        linie(x - SK(20), y - SK(10), rx + SK(4), ry - SK(2), sil ? F_LINIE : P_GOLD + 5);
    }
    for (i = 2; i >= 0; i--) {
        int rx = x - SK(46) - i * SK(30), ry = y - SK(14) + (int)(SK(2) * sinf(ph * 0.3f + i));
        rentier(rx, ry, k, ph + i * 5, i == 2, sil);
    }
    /* Kufen */
    linie(x - SK(24), y + SK(6), x + SK(24), y + SK(6), sil ? F_LINIE : P_GOLD + 5);
    linie(x - SK(24), y + SK(7), x + SK(24), y + SK(7), sil ? F_LINIE : P_GOLD + 3);
    for (i = 0; i < 6; i++) px(x - SK(24) - (int)(SK(5) * sinf(i * 0.6f)), y + SK(6) - SK(i * 2), sil ? F_LINIE : P_GOLD + 6);
    rechteck(x - SK(14), y, 2, SK(6), sil ? F_LINIE : P_GOLD + 3); rechteck(x + SK(14), y, 2, SK(6), sil ? F_LINIE : P_GOLD + 3);
    /* Sack mit Geschenken */
    if (!sil) {
        fkreis(x + SK(10), y - SK(16), SK(11), P_REH + 5); fkreis(x + SK(7), y - SK(19), SK(6), P_REH + 6);
        rechteck(x + SK(2), y - SK(30), SK(7), SK(7), F_GRUEN); rechteck(x + SK(5), y - SK(30), 1, SK(7), P_GOLD + 6);
        rechteck(x + SK(12), y - SK(28), SK(6), SK(6), F_BLAU);
    } else fkreis(x + SK(10), y - SK(16), SK(11), F_LINIE);
    if (mit_wm) wm_mini(x - SK(4), y - SK(12), k, sil);
    /* Schlittenkasten */
    for (i = 0; i < SK(14); i++) {
        int l = x - SK(22) + (i < SK(4) ? SK(4) - i : 0), r = x + SK(20) + (i > SK(4) ? 0 : 0);
        rechteck(l, y - SK(8) + i - SK(6), r - l, 1, sil ? F_LINIE : (i < 2 ? P_GOLD + 5 : P_ROT + (i < SK(5) ? 5 : 3)));
    }
    if (!sil) {
        rechteck(x + SK(18), y - SK(26), SK(5), SK(20), P_ROT + 4);                       /* hohe Lehne */
        rechteck(x + SK(18), y - SK(26), SK(5), 2, P_GOLD + 6);
        for (i = 0; i < 5; i++) px(x - SK(14) + i * SK(7), y - SK(6), P_GOLD + 7);
    } else rechteck(x + SK(18), y - SK(26), SK(5), SK(20), F_LINIE);
    #undef SK
}

/* Sprechblase des Erzaehlers: wie eine Seite aus einem Maerchenbuch */
static void buchseite(const char *text_s)
{
    char zeile[6][44];
    int n = 0, len = 0, i, h, y0;
    const char *s = text_s, *wort;
    zeile[0][0] = 0;
    while (*s && n < 6) {
        int wl = 0, wb = 0;
        const char *p;
        while (*s == ' ') s++;
        wort = s;
        while (*s && *s != ' ') { s++; wb++; }
        for (p = wort; p < s;) { zeichen(&p); wl++; }
        if (len + (len ? 1 : 0) + wl > 35) { n++; if (n >= 6) break; zeile[n][0] = 0; len = 0; }
        if (len) { strcat(zeile[n], " "); len++; }
        strncat(zeile[n], wort, (size_t)wb);
        len += wl;
    }
    if (zeile[n][0]) n++;
    h = n * 15 + 12;
    y0 = 196 - h;
    rechteck(10, y0 + 2, W - 16, h, F_LINIE);
    rechteck(6, y0, W - 12, h, P_REH + 6);
    rechteck(8, y0 + 2, W - 16, h - 4, P_FLAMME + 7);
    rechteck(8, y0 + 2, W - 16, 1, P_GOLD + 4); rechteck(8, y0 + h - 3, W - 16, 1, P_GOLD + 4);
    for (i = 0; i < 4; i++) {   /* verzierte Ecken */
        int ex = i & 1 ? W - 14 : 10, ey = i & 2 ? y0 + h - 8 : y0 + 4;
        rechteck(ex, ey, 4, 4, P_GOLD + 5); px(ex + 1, ey + 1, P_GOLD + 7);
    }
    for (i = 0; i < n; i++) text_roh(18, y0 + 7 + i * 15, zeile[i], P_REH + 0, 1);
}

static void geschichte_zeichnen(void)
{
    const Buehne *b = &BUEHNE[g_szene];
    int gy = 150, wer = (g_phase == 1 && g_satz >= 0) ? saetze[g_satz].wer : -1, redet = g_phase == 1 && g_ende_timer == 0;
    int zx = 214, mx = 0, cam = (int)g_cam, i;
    int nacht = b->bg == BG_NACHT || b->bg == BG_STURM;
    int fest = g_szene == SZ_ENDE || g_szene == SZ_WEIHNACHT || g_szene == SZ_SCHLUSS;
    float alt_kam = kam;
    int alt_h = huegelig;
    lichter_n = 0;
    huegelig = 0;
    kam = g_szene * 300 + tick_nr * 0.15f + g_cam;
    switch (b->bg) {
    case BG_EISSEE: case BG_BERG: welt_eissee(); break;
    case BG_WALD: welt_wald(); break;
    case BG_HOEHLE: bg_hoehle(); break;
    case BG_BOB: bg_bob(); break;
    default: welt_nacht();
    }
    huegelig = alt_h; kam = alt_kam;
    /* grosser Mond zum Schluss (der Schlitten fliegt davor vorbei) */
    if (g_szene == SZ_SCHLUSS || g_szene == SZ_MAERCHEN) {
        int mx0 = 118 - cam / 4;
        licht(mx0, 50, 52, L_KALT);
        fkreis(mx0, 50, 27, F_SCHNEE3); fkreis(mx0, 50, 26, F_SCHNEE2); fkreis(mx0 - 4, 46, 21, F_WEISS);
        fkreis(mx0 - 10, 56, 4, F_SCHNEE2); fkreis(mx0 + 10, 42, 3, F_SCHNEE2); fkreis(mx0 + 4, 62, 2, F_SCHNEE2);
    }
    /* Wintersterne am Himmel: wirbeln weg (Vorgeschichte) und kommen zurueck (Finale) */
    if (g_szene == SZ_PROLOG || g_szene == SZ_FINALE || fest || g_szene == SZ_MAERCHEN) {
        for (i = 0; i < 14; i++) {
            unsigned h = (unsigned)((i + 3) * 2654435761u);
            int hx = 16 + (int)((h >> 8) % 288) - cam / 3, hy = 8 + (int)((h >> 18) % 56);
            float p = g_szene == SZ_PROLOG ? g_sterne_weg * 1.6f - i * 0.04f : g_szene == SZ_FINALE ? 1.0f - g_sterne_weg * 1.4f + i * 0.03f : 0;
            int x = hx, y = hy;
            if (p > 0) {
                float q = p > 1 ? 1 : p, wirbel = 34 * q * (1 - q) * 3;
                if (g_szene == SZ_PROLOG) { x = hx - (int)(q * q * (hx + 90)) + (int)(cosf(q * 14 + i) * wirbel); y = hy - (int)(q * 12) + (int)(sinf(q * 14 + i) * wirbel); }
                else { int zx2 = 60 + i * 17 - cam, zy2 = gy - 8; x = hx + (int)((zx2 - hx) * q) + (int)(cosf(q * 12 + i) * wirbel); y = hy + (int)((zy2 - hy) * q) + (int)(sinf(q * 12 + i) * wirbel); }
                if (q < 1 && ((tick_nr + i) % 3) == 0) teilchen(x, y, 0, 0.1f, F_GELB, 14, 0);
            }
            if (x > -10 && x < W + 10) {
                bild(&D_STERN, x - 4, y - 5 + (int)(sinf(tick_nr * 0.1f + i) * 1.5f));
            }
        }
    }
    /* Kulissen */
    if (nacht && b->bg != BG_STURM && g_szene != SZ_PROLOG) doerfchen(131, 0.45f);
    if (g_szene == SZ_PROLOG || g_szene == SZ_MAERCHEN) doerfchen(131, 0.45f);
    if (g_szene == SZ_NACHT || g_szene == SZ_MAERCHEN) laterne(130 - cam, 140);
    if (g_szene == SZ_FINALE || g_szene == SZ_PROLOG) laterne(100 - cam, 140);
    if (g_szene == SZ_ENDE || g_szene == SZ_SCHLUSS) { laterne(96 - cam, 140); weihnachtsbaum(212 - cam, 142, 86); }
    if (g_szene == SZ_WEIHNACHT) weihnachtsbaum(226 - cam, 142, 86);
    if (g_szene == SZ_ANFANG) strahlen(170, 12, -7, 128, L_WARM, 0);
    if (b->bg == BG_WALD) strahlen(20, 10, 9, 118, L_WARM, 2);
    /* Boden glitzert */
    if (b->bg == BG_EISSEE || b->bg == BG_BERG || nacht) boden_glitzern(134, 196, 60);
    else if (b->bg == BG_WALD || b->bg == BG_BOB) boden_glitzern(124, 196, 50);
    /* Weihnachtsschlitten */
    if (g_szene == SZ_WEIHNACHT && (g_phase != 2 || g_sl_t < 2)) {
        int x, y, k;
        schlitten_bahn(g_sl_t, &x, &y, &k);
        schlitten_zeichnen(x - cam, y, k, g_wm_x == 0, 0);
    }
    if (g_szene == SZ_NACHT && g_phase == 1 && g_satz >= 0 && saetze[g_satz].nr == 44 && g_timer < 330)   /* fliegt am Himmel vorbei */
        schlitten_zeichnen(380 - g_timer * 3 / 2, 30 + (int)(6 * sinf(g_timer * 0.05f)), 5, 1, 0);
    if (g_szene == SZ_SCHLUSS && g_zeit > 50 && g_zeit < 340)                                            /* Schattenriss vor dem Mond */
        schlitten_zeichnen(420 - (g_zeit - 50) * 2 - cam / 4, 66 + (int)(6 * sinf(g_zeit * 0.03f)) - (g_zeit - 50) / 12, 8, 1, 1);
    teilchen_zeichnen();
    if (b->bg == BG_STURM) flocken(2.5f, F_WEISS, F_SCHNEE2);
    else if (g_szene == SZ_PROLOG && g_sterne_weg > 0 && g_sterne_weg < 1) flocken(2.0f, F_WEISS, F_SCHNEE2);
    else if (b->bg != BG_BOB) flocken(0.3f, F_WEISS, F_SCHNEE2);
    /* der Nordwind (am Himmel, hinter allen) */
    if (b->nordwind) {
        int laune = (g_szene == SZ_PROLOG || g_szene == SZ_NORDWIND) ? 0
                  : (g_szene == SZ_FINALE && g_satz >= 0 && saetze[g_satz].nr < 30) ? 1 : 2;
        int spricht = wer == 2 && redet;
        int blasen = !spricht && (g_szene == SZ_PROLOG || g_szene == SZ_NORDWIND
                     || (g_szene == SZ_FINALE && g_satz >= 0 && saetze[g_satz].nr == 31 && g_sterne_weg < 1)
                     || (g_szene == SZ_WEIHNACHT && g_phase == 2 && g_pt > 70));
        int ny = 44 + (int)(4 * sinf(tick_nr * 0.04f)) + (fest ? (int)(8 * cosf(g_zeit * 0.04f)) : 0);
        nordwind_zeichnen(g_nw_x - cam, ny, (int)(g_nw_r + 0.5f), wer == 2 ? sprecher_mund : 0, laune, blasen);
        if (wer == 2) zx = g_nw_x - cam;
    }
    /* Merle (faehrt am Anfang ins Bild) */
    if (b->merle) {
        const Bild *mb;
        int jubel = fest || (g_satz >= 0 && g_phase == 1 && (saetze[g_satz].nr == 6 || saetze[g_satz].nr == 31));
        int hopp, atem = ((tick_nr / 40) & 1);
        if (g_szene == SZ_WEIHNACHT) jubel = g_geschenk == 3 || g_phase == 2;
        mx = b->merle - 90 + (g_zeit < 60 ? g_zeit * 3 / 2 : 90);
        if (mx > b->merle) mx = b->merle;
        mx -= cam;
        mb = (jubel && (tick_nr / 20) & 1) ? &M_WINK : (g_zeit < 60 ? (((tick_nr / 10) & 1) ? &M_LAUF1 : &M_LAUF2) : &M_LAUF2);
        if (b->schlitten && g_zeit < 60) mb = &M_SCHLITTEN;
        hopp = jubel ? -(int)fabsf(sinf(tick_nr * 0.16f) * 7) : -atem;
        schatten(mx + 21, gy + 1, 17 + hopp / 2, 3);
        bild_gross(mb, mx, gy - mb->h * 2 + 1 + hopp, 2);
        if (g_szene == SZ_ENDE || g_szene == SZ_SCHLUSS) bild_gross(&D_KRONE, mx + 10, gy - mb->h * 2 - 12 + hopp, 2);
        if (nacht && !jubel) dampf(mx + 30, gy - 52, (int)tick_nr);       /* Atemwoelkchen in der kalten Nacht */
    }
    /* Pino */
    if (b->pino) {
        int px0 = b->pino;
        if (g_szene == SZ_HOEHLE && g_zeit < 90) px0 = 330 - (330 - b->pino) * g_zeit / 90;   /* watschelt herein */
        px0 -= cam;
        schatten(px0, gy + 1, 13, 3);
        g_pino_froh = fest;
        pino_buehne(px0, gy, wer == 1 && redet, sprecher_mund);
        g_pino_froh = 0;
        if (wer == 1) zx = px0;
    }
    /* Weihnachtsmann zu Fuss */
    if (g_szene == SZ_WEIHNACHT && g_wm_x) {
        int gibt = g_phase == 1 && g_satz >= 0 && saetze[g_satz].nr == 39 && g_timer > 60 && g_geschenk < 2;
        int geht = (g_phase == 0 && g_pt > 235 && g_wm_x < 160) || (g_phase == 2 && g_pt < 50);
        weihnachtsmann_zeichnen(g_wm_x - cam, gy, wer == 3 ? sprecher_mund : 0, wer == 3 && redet,
                                (g_phase == 1 && saetze[g_satz].nr == 43) || (g_phase == 0 && g_pt > 280), geht, gibt);
        if (wer == 3) zx = g_wm_x - cam;
    }
    /* Geschenk */
    if (g_szene == SZ_WEIHNACHT && g_geschenk) {
        int x0 = 120 - cam, y0 = 106, x1 = 74 - cam, y1 = gy + 2;
        if (g_geschenk == 1) {
            float u = g_gk_t / 50.0f;
            int x = x0 + (int)((x1 - x0) * u), y = y0 + (int)((y1 - y0) * u) - (int)(40 * sinf(u * 3.1416f));
            geschenk(x, y, 0, 0);
        } else {
            schatten(x1, gy + 2, 13, 2);
            geschenk(x1, y1, g_geschenk == 3, g_gk_t);
        }
    }
    /* Knopf */
    if (b->knopf) {
        int kx = b->knopf - cam;
        if (g_szene == SZ_PROLOG && wer == 2) kx += ((tick_nr / 2) & 1) ? 1 : -1;   /* bibbert im Wind */
        g_knopf_jubel = fest && wer != 0;
        g_knopf_hut = (g_phase == 1 && g_satz >= 0 && (saetze[g_satz].nr == 1 || saetze[g_satz].nr == 40) && g_timer < 70) ? (g_timer < 35 ? g_timer / 4 : (70 - g_timer) / 4) : 0;
        knopf_zeichnen(kx, gy, wer == 0 ? sprecher_mund : 0, wer == 0 ? sprecher_pegel : 0, wer == 0 && redet);
        g_knopf_jubel = 0; g_knopf_hut = 0;
        if (wer == 0) zx = kx;
    }
    /* Licht ueber allem */
    lichter_zeichnen();
    if (g_blitz_t > 0) licht(g_blitz_x, g_blitz_y, g_blitz_t * 3, L_WARM);
    /* Wetter vorne */
    if (b->bg == BG_STURM) { grosse_flocken(36, 2.6f); windboeen(12, -1); }
    else if (g_szene == SZ_PROLOG && g_sterne_weg > 0 && g_sterne_weg < 1) { grosse_flocken(26, 2.2f); windboeen(10, -1); }
    else if (b->bg != BG_BOB && b->bg != BG_HOEHLE) grosse_flocken(nacht ? 10 : 6, 0.3f);
    vignette(b->bg == BG_STURM ? 4 : 2);
    /* Kinobalken */
    {
        int bal = g_zeit / 2 > 13 ? 13 : g_zeit / 2;
        rechteck(0, 0, W, bal, F_SCHWARZ);
        rechteck(0, H - bal, W, bal, F_SCHWARZ);
    }
    /* Titel */
    if (g_szene == SZ_MAERCHEN && g_phase == 0) {
        int a = g_pt;
        if (a > 20) text_mitte(34, "Merles", (a / 6) % 9 ? P_GOLD + 6 : P_GOLD + 7, 2);
        if (a > 35) text_mitte(56, "Winterflitzer", (a / 6) % 9 ? P_GOLD + 6 : P_GOLD + 7, 2);
        if (a > 80) text_mitte(84, "Ein Wintermärchen", F_WEISS, 1);
    }
    if ((g_szene == SZ_WEIHNACHT || g_szene == SZ_SCHLUSS) && g_phase == 2 && g_pt > 90) {
        int c = (g_pt / 6) % 7 ? P_GOLD + 6 : P_GOLD + 7;
        if (g_szene == SZ_SCHLUSS && g_pt > 140) { text_mitte(74, "Ende", c, 3); text_mitte(108, "Frohe Weihnachten, Merle!", F_WEISS, 1); }
        else if (g_szene == SZ_WEIHNACHT) text_mitte(84, "Frohe Weihnachten!", c, 2);
    }
    if (g_phase == 1 && g_satz >= 0) {
        if (saetze[g_satz].wer == 4) buchseite(saetze[g_satz].text);
        else sprechblase(saetze[g_satz].text, saetze[g_satz].wer, zx, 1);
    }
    text(4, 3, "Enter = weiter", F_GRAU2, 1);
}

static void geschichte_auto(Eingabe *e) { if (g_phase == 1 && g_timer > 150 && g_timer % 30 == 0) e->ok = 1; }

/* Merles Winterflitzer – Raetselhuette (wird in spiel.c eingebunden).
   Pino der Pinguin stellt Aufgaben: Rechnen, Woerter schreiben, Bilderpuzzle,
   und in der zweiten Haelfte neue Spiele: Memory, Sternenfang, Melodie nachspielen.
   Falsche Antworten kosten nichts. */

enum { R_RECHNEN, R_WORT, R_PUZZLE, R_MEMORY, R_FANG, R_MELODIE };
/* Memory */
static int m_bild[16], m_status[16], m_n, m_spalten, m_cur, m_erste, m_zweite, m_warte, m_gefunden;
/* Sternenfang */
#define FANG_N 24
static struct { float x, y, v; int typ; } f_ding[FANG_N];    /* typ 0 frei, 1 Stern, 2 Eiszapfen, 3 Herz */
static float f_x;
static int f_gefangen, f_ziel, f_autsch, f_spawn;
/* Melodie */
static int s_folge[8], s_len, s_ziel, s_pos, s_phase, s_t, s_licht, s_licht_t;   /* phase 0 vorspielen, 1 nachspielen */
static int r_art, r_nr, r_anzahl, r_fertig, r_timer, r_meldung_zeit, r_gut;
static const char *r_meldung;
/* Rechnen */
static int r_a, r_b, r_minus, r_loesung, r_wahl, r_opt[3], r_opt_falsch[3], r_eingabe;
/* Wort */
static const char *r_wort;
static int r_pos, r_fehler, r_salat_n, r_salat_wahl;
static char r_salat[16];
static int r_salat_weg[16];
/* Puzzle */
#define PB 120
static unsigned char r_bild[PB * PB];
static int r_teile, r_rot[16], r_cur;

static const char *const WOERTER[3][8] = {
    {"EIS", "HERZ", "MOND", "BAUM", "STERN", "TASSE", "KRONE", "MUND"},
    {"STERN", "KRONE", "TASSE", "TRUHE", "PINGUIN", "TANNE", "SCHNEE", "MOND"},
    {"PINGUIN", "SCHNEEMANN", "SCHLITTEN", "KRONE", "TRUHE", "STERNE", "TANNE", "HERZEN"},
};

static void r_aufgabe_rechnen(void)
{
    int max = stufe == 0 ? 10 : stufe == 1 ? 20 : 100, i, j;
    r_minus = r_nr == 1 || (stufe > 0 && zuf(2));
    if (r_minus) { r_a = 2 + zuf(max - 1); r_b = 1 + zuf(r_a); if (r_b > r_a) r_b = r_a; r_loesung = r_a - r_b; }
    else { r_a = 1 + zuf(max - 1); r_b = 1 + zuf(max - r_a); r_loesung = r_a + r_b; }
    r_opt[0] = r_loesung;
    for (i = 1; i < 3; i++) {
        int v;
        do { v = r_loesung + (zuf(2) ? 1 : -1) * (1 + zuf(stufe == 2 ? 10 : 3)); for (j = 0; j < i; j++) if (r_opt[j] == v) v = -1; } while (v < 0);
        r_opt[i] = v;
    }
    for (i = 2; i > 0; i--) { j = zuf(i + 1); { int t = r_opt[i]; r_opt[i] = r_opt[j]; r_opt[j] = t; } }
    memset(r_opt_falsch, 0, sizeof r_opt_falsch);
    r_wahl = 1; r_eingabe = -1;
}

static void r_aufgabe_wort(void)
{
    int i, n;
    static int benutzt;
    if (r_nr == 0) benutzt = 0;
    do { i = zuf(8); } while (benutzt & (1 << i));
    benutzt |= 1 << i;
    r_wort = WOERTER[stufe][i];
    r_pos = 0; r_fehler = 0;
    n = (int)strlen(r_wort);
    for (i = 0; i < n; i++) r_salat[i] = r_wort[i];
    r_salat[n] = 'A' + zuf(26); r_salat[n + 1] = 'A' + zuf(26);
    r_salat_n = n + 2;
    for (i = r_salat_n - 1; i > 0; i--) { int j = zuf(i + 1); char t = r_salat[i]; r_salat[i] = r_salat[j]; r_salat[j] = t; }
    memset(r_salat_weg, 0, sizeof r_salat_weg);
    r_salat_wahl = 0;
}

static void r_puzzle_bild(void)
{
    /* Szene in den Bildschirmpuffer malen und ausschneiden */
    int y, i;
    int alt_look = look, alt_str = strecke;
    float alt_kam = kam;
    look = 0; strecke = 0; kam = 140;
    welt_eissee();
    bild_gross(&D_SCHNEEMANN, 190, 160 - 44, 2);
    bild_gross(&M_WINK, 120, 160 - 62, 2);
    for (i = 0; i < 3; i++) bild(&D_STERN, 110 + i * 40, 54 + (i & 1) * 8);
    for (y = 0; y < PB; y++) memcpy(r_bild + y * PB, fb + (y + 50) * W + 100, PB);
    look = alt_look; strecke = alt_str; kam = alt_kam;
}

static void r_aufgabe_puzzle(void)
{
    int i, n;
    r_teile = stufe == 0 ? 2 : 3;
    n = r_teile * r_teile;
    for (i = 0; i < n; i++) r_rot[i] = zuf(4);
    r_rot[zuf(n)] = 1 + zuf(3);
    if (stufe == 0) r_rot[zuf(n)] = 2;
    r_cur = 0;
    r_puzzle_bild();
}

static void r_aufgabe_memory(void)
{
    int i, paare = stufe == 0 ? 3 : stufe == 1 ? 6 : 8;
    m_n = paare * 2; m_spalten = paare == 3 ? 3 : 4;
    for (i = 0; i < m_n; i++) { m_bild[i] = i / 2; m_status[i] = 0; }
    for (i = m_n - 1; i > 0; i--) { int j = zuf(i + 1), t = m_bild[i]; m_bild[i] = m_bild[j]; m_bild[j] = t; }
    m_cur = 0; m_erste = m_zweite = -1; m_warte = 0; m_gefunden = 0;
}
static void r_aufgabe_fang(void)
{
    memset(f_ding, 0, sizeof f_ding);
    f_x = W / 2; f_gefangen = 0; f_autsch = 0; f_spawn = 30;
    f_ziel = stufe == 0 ? 15 : stufe == 1 ? 20 : 25;
}
static void s_vorspielen(void) { s_phase = 0; s_pos = 0; s_t = -40; }
static void r_aufgabe_melodie(void)
{
    int i;
    for (i = 0; i < 8; i++) s_folge[i] = zuf(4);
    s_len = stufe == 0 ? 2 : 3;
    s_ziel = stufe == 0 ? 4 : stufe == 1 ? 5 : 6;
    s_licht = -1; s_licht_t = 0;
    s_vorspielen();
}

static void raetsel_start(int art)
{
    r_art = art; r_nr = 0; r_fertig = 0; r_timer = 0; r_meldung = NULL; r_gut = 0;
    r_anzahl = art == R_RECHNEN || art == R_WORT ? 3 : 1;
    zz += 991 + tick_nr;
    if (art == R_RECHNEN) r_aufgabe_rechnen();
    else if (art == R_WORT) r_aufgabe_wort();
    else if (art == R_PUZZLE) r_aufgabe_puzzle();
    else if (art == R_MEMORY) r_aufgabe_memory();
    else if (art == R_FANG) r_aufgabe_fang();
    else r_aufgabe_melodie();
    musik_lautstaerke(art == R_MELODIE ? 25 : 60);
    g_ende_timer = 0;
    pino_sagt(SZ_RECHNEN + art);
}

static void r_richtig(int bonus)
{
    pino_kurz(SZ_RICHTIG);
    sterne += bonus; ton(T_TRUHE); glitzer(W / 2, 90, 24);
    r_meldung = r_nr + 1 < r_anzahl ? "Richtig! Super!" : "Alles geschafft!"; r_meldung_zeit = 70; r_gut = 1;
}
static void r_falsch(void) { pino_kurz(SZ_FALSCH); ton(T_BREMS); r_meldung = "Fast! Probier nochmal!"; r_meldung_zeit = 60; r_gut = 0; }

/* gibt 1 zurueck, wenn die Huette fertig ist */
static int raetsel_tick(const Eingabe *e)
{
    int ok_neu = gedrueckt(e->ok, alt.ok);
    if (pino_satz != -1) {          /* Pino spricht */
        int m;
        pino_timer++;
        if (mund_jetzt(pino_timer, &m)) sprecher_mund = m;
        else { sprecher_mund = 0; if (pino_satz == -2 || ++g_ende_timer > 20) pino_satz = -1; }
        if (pino_satz >= 0) {
            if (ok_neu && pino_timer > 15) { stimme_stop(); pino_satz = -1; sprecher_mund = 0; }
            return 0;
        }
    }
    r_timer++;
    if (r_meldung_zeit > 0) {
        r_meldung_zeit--;
        if (r_meldung_zeit == 0 && r_gut) {
            r_meldung = NULL;
            r_nr++;
            if (r_nr >= r_anzahl) { r_fertig = 1; musik_lautstaerke(100); return 1; }
            if (r_art == R_RECHNEN) r_aufgabe_rechnen();
            else if (r_art == R_WORT) r_aufgabe_wort();
        }
        if (r_gut) return 0;
    }
    if (r_timer < 20) return 0;
    if (r_art == R_RECHNEN) {
        if (gedrueckt(e->links, alt.links) && r_wahl > 0) { r_wahl--; ton(T_KLICK); r_eingabe = -1; }
        if (gedrueckt(e->rechts, alt.rechts) && r_wahl < 2) { r_wahl++; ton(T_KLICK); r_eingabe = -1; }
        if (e->zeichen >= '0' && e->zeichen <= '9') {
            int v = (r_eingabe < 0 ? 0 : r_eingabe) * 10 + (e->zeichen - '0');
            r_eingabe = v > 199 ? e->zeichen - '0' : v; ton(T_KLICK);
        }
        if (e->zeichen == 8) r_eingabe = r_eingabe >= 10 ? r_eingabe / 10 : -1;
        if (ok_neu || (r_eingabe >= 0 && r_eingabe == r_loesung && r_eingabe >= 10)) {
            int antwort = r_eingabe >= 0 ? r_eingabe : r_opt[r_wahl];
            if (antwort == r_loesung) r_richtig(5);
            else { int i; for (i = 0; i < 3; i++) if (r_opt[i] == antwort) r_opt_falsch[i] = 1; r_falsch(); }
            r_eingabe = -1;
        }
    } else if (r_art == R_WORT) {
        int c = 0, n = (int)strlen(r_wort), i;
        if (gedrueckt(e->links, alt.links)) { do { r_salat_wahl = (r_salat_wahl + r_salat_n - 1) % r_salat_n; } while (r_salat_weg[r_salat_wahl]); ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts)) { do { r_salat_wahl = (r_salat_wahl + 1) % r_salat_n; } while (r_salat_weg[r_salat_wahl]); ton(T_KLICK); }
        if (ok_neu || gedrueckt(e->hoch, alt.hoch)) c = r_salat[r_salat_wahl];
        if (e->zeichen >= 'A' && e->zeichen <= 'Z') c = e->zeichen;
        if (c) {
            if (c == r_wort[r_pos]) {
                for (i = 0; i < r_salat_n; i++) if (!r_salat_weg[i] && r_salat[i] == c) { r_salat_weg[i] = 1; break; }
                r_pos++; r_fehler = 0; ton(T_STERN);
                if (r_salat_weg[r_salat_wahl]) for (i = 0; i < r_salat_n && r_salat_weg[r_salat_wahl]; i++) r_salat_wahl = (r_salat_wahl + 1) % r_salat_n;
                if (r_pos >= n) r_richtig(5);
            } else { r_fehler++; r_falsch(); r_meldung = "Hmm, ein anderer Buchstabe!"; }
        }
    } else if (r_art == R_MEMORY) {
        int sp = m_spalten;
        if (m_warte > 0) {   /* zwei verschiedene Karten kurz zeigen, dann wieder umdrehen */
            if (--m_warte == 0) { m_status[m_erste] = 0; m_status[m_zweite] = 0; m_erste = m_zweite = -1; }
            return 0;
        }
        if (gedrueckt(e->links, alt.links) && m_cur % sp > 0) { m_cur--; ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts) && m_cur % sp < sp - 1 && m_cur + 1 < m_n) { m_cur++; ton(T_KLICK); }
        if (gedrueckt(e->hoch, alt.hoch) && m_cur >= sp) { m_cur -= sp; ton(T_KLICK); }
        if (gedrueckt(e->runter, alt.runter) && m_cur + sp < m_n) { m_cur += sp; ton(T_KLICK); }
        if (ok_neu && m_status[m_cur] == 0) {
            m_status[m_cur] = 1; ton(T_SPRUNG);
            if (m_erste < 0) m_erste = m_cur;
            else {
                m_zweite = m_cur;
                if (m_bild[m_erste] == m_bild[m_zweite]) {
                    m_status[m_erste] = m_status[m_zweite] = 2; m_erste = m_zweite = -1;
                    m_gefunden++; sterne += 2; ton(T_HERZ); glitzer(W / 2, 90, 10);
                    if (m_gefunden * 2 >= m_n) { r_richtig(15); r_meldung_zeit = 120; }
                } else m_warte = 55;
            }
        }
    } else if (r_art == R_FANG) {
        int i;
        float tempo = stufe == 0 ? 2.4f : stufe == 1 ? 3.0f : 3.6f;
        if (f_autsch > 0) f_autsch--;
        else {
            if (e->links) f_x -= tempo;
            if (e->rechts) f_x += tempo;
        }
        if (f_x < 50) f_x = 50;
        if (f_x > 250) f_x = 250;
        if (--f_spawn <= 0) {
            for (i = 0; i < FANG_N; i++) if (!f_ding[i].typ) break;
            if (i < FANG_N) {
                int z = zuf(100), zapfen_anteil = stufe == 0 ? 12 : stufe == 1 ? 22 : 30;
                f_ding[i].typ = z < zapfen_anteil ? 2 : z > 95 ? 3 : 1;
                f_ding[i].x = 56 + zuf(190); f_ding[i].y = 30;
                f_ding[i].v = 0.7f + zuff() * 0.5f + stufe * 0.25f;
            }
            f_spawn = (stufe == 0 ? 34 : stufe == 1 ? 28 : 22) + zuf(14);
        }
        for (i = 0; i < FANG_N; i++) {
            if (!f_ding[i].typ) continue;
            f_ding[i].y += f_ding[i].v;
            if (f_ding[i].y > 106 && f_ding[i].y < 128 && fabsf(f_ding[i].x - f_x) < 16) {
                if (f_ding[i].typ == 2) { if (!f_autsch) { f_autsch = 50; ton(T_AUTSCH); } }
                else { f_gefangen++; sterne++; ton(f_ding[i].typ == 3 ? T_HERZ : T_STERN); glitzer((int)f_ding[i].x, 110, 5);
                       if (f_ding[i].typ == 3) f_gefangen += 2; }
                f_ding[i].typ = 0;
                if (f_gefangen >= f_ziel) { f_gefangen = f_ziel; r_richtig(10); r_meldung_zeit = 120; memset(f_ding, 0, sizeof f_ding); break; }
            } else if (f_ding[i].y > 172) f_ding[i].typ = 0;
        }
    } else if (r_art == R_MELODIE) {
        int taste = -1;
        if (s_licht_t > 0 && --s_licht_t == 0) s_licht = -1;
        if (s_phase == 0) {      /* Pino spielt vor */
            s_t++;
            if (s_t >= 0 && s_t % 34 == 0) {
                if (s_pos < s_len) { s_licht = s_folge[s_pos]; s_licht_t = 24; ton(T_GLOCKE1 + s_licht); s_pos++; }
                else { s_phase = 1; s_pos = 0; }
            }
            return 0;
        }
        if (gedrueckt(e->hoch, alt.hoch)) taste = 0;
        if (gedrueckt(e->rechts, alt.rechts)) taste = 1;
        if (gedrueckt(e->runter, alt.runter)) taste = 2;
        if (gedrueckt(e->links, alt.links)) taste = 3;
        if (ok_neu) { s_vorspielen(); return 0; }   /* nochmal anhoeren */
        if (taste >= 0) {
            s_licht = taste; s_licht_t = 18; ton(T_GLOCKE1 + taste);
            if (taste == s_folge[s_pos]) {
                if (++s_pos >= s_len) {
                    sterne += 2;
                    if (s_len >= s_ziel) { r_richtig(15); r_meldung_zeit = 120; }
                    else { s_len++; s_vorspielen(); s_t = -70; r_meldung = "Super! Jetzt ein Ton mehr!"; r_meldung_zeit = 60; r_gut = 0; glitzer(W / 2, 90, 10); }
                }
            } else { r_falsch(); r_meldung = "Fast! Hör nochmal genau zu!"; s_vorspielen(); s_t = -70; }
        }
    } else {
        int n = r_teile;
        if (gedrueckt(e->links, alt.links) && r_cur % n > 0) { r_cur--; ton(T_KLICK); }
        if (gedrueckt(e->rechts, alt.rechts) && r_cur % n < n - 1) { r_cur++; ton(T_KLICK); }
        if (gedrueckt(e->hoch, alt.hoch) && r_cur >= n) { r_cur -= n; ton(T_KLICK); }
        if (gedrueckt(e->runter, alt.runter) && r_cur < n * n - n) { r_cur += n; ton(T_KLICK); }
        if (ok_neu) {
            int i, alle = 1;
            r_rot[r_cur] = (r_rot[r_cur] + 1) & 3; ton(T_SPRUNG);
            for (i = 0; i < n * n; i++) if (r_rot[i]) alle = 0;
            if (alle) { r_richtig(15); r_meldung_zeit = 150; }
        }
    }
    return 0;
}

/* ---------- Zeichnen ---------- */
static void huette(void)
{
    int x, y;
    /* Holzwand */
    for (y = 0; y < 150; y++) memset(fb + y * W, (y / 10) & 1 ? F_HOLZ : F_BRAUN, W);
    for (y = 9; y < 150; y += 10) memset(fb + y * W, F_HOLZ2, W);
    /* Fenster mit Schneefall */
    rechteck(240, 14, 66, 54, F_HOLZ2);
    for (y = 18; y < 64; y++) memset(fb + y * W + 244, P_HIMMEL + (y - 18), 58);
    for (x = 0; x < 12; x++) px(246 + (int)(x * 4.7f + tick_nr * 0.2f) % 56, 18 + (int)(x * 13 + tick_nr * 0.4f) % 46, F_WEISS);
    rechteck(272, 18, 3, 46, F_HOLZ2); rechteck(244, 40, 58, 3, F_HOLZ2);
    rechteck(240, 64, 66, 4, F_WEISS);
    /* Boden */
    for (y = 150; y < H; y++) memset(fb + y * W, (y & 2) ? F_HOLZ2 : F_BRAUN, W);
    /* Pino */
    {
        int py0 = 150 - 26 + (((tick_nr / 20) & 1) ? -2 : 0), auf = pino_satz != -1 ? (sprecher_mund == 0 ? 0 : sprecher_mund == 2 ? 3 : sprecher_mund == 1 ? 1 : 2) : 0;
        bild_gross(&D_PINGUIN, 266, py0, 2);
        if (auf) {   /* Schnabel auf */
            rechteck(277, py0 + 8, 6, 2, F_ORANGE);
            rechteck(277, py0 + 10, 6, auf, F_LINIE);
            rechteck(277, py0 + 10 + auf, 6, 2, F_ORANGE);
        }
        bild(&D_KRONE, 270, py0 - 8);
    }
    /* Merle */
    bild_gross(&M_WINK, 6, 190 - 62, 2);
}

static void r_karte(int x, int y, int w, int h, int c)
{
    rechteck(x + 2, y + 2, w, h, F_LINIE);
    rechteck(x, y, w, h, c);
    rechteck(x, y, w, 1, F_WEISS); rechteck(x, y, 1, h, F_WEISS);
    rechteck(x, y + h - 1, w, 1, F_LINIE); rechteck(x + w - 1, y, 1, h, F_LINIE);
}

static void wort_bild(const char *w, int cx, int cy)
{
    if (!strcmp(w, "STERN") || !strcmp(w, "STERNE")) { bild_gross(&D_STERN, cx - 18, cy - 20, 4); if (w[5]) { bild_gross(&D_STERN, cx + 14, cy - 4, 2); bild_gross(&D_STERN, cx - 34, cy - 2, 2); } }
    else if (!strcmp(w, "HERZ") || !strcmp(w, "HERZEN")) { bild_gross(&D_HERZ, cx - 18, cy - 16, 4); if (w[4]) bild_gross(&D_HERZ, cx + 16, cy, 2); }
    else if (!strcmp(w, "MOND")) { kreis(cx, cy, 18, F_GELB); kreis(cx + 9, cy - 6, 16, F_DUNKEL); }
    else if (!strcmp(w, "BAUM") || !strcmp(w, "TANNE")) tanne(cx, cy + 22, 44, F_TANNE, F_TANNE2, F_WEISS);
    else if (!strcmp(w, "TASSE")) bild_gross(&D_TASSE, cx - 21, cy - 16, 3);
    else if (!strcmp(w, "KRONE")) bild_gross(&D_KRONE, cx - 16, cy - 12, 3);
    else if (!strcmp(w, "PINGUIN")) bild_gross(&D_PINGUIN, cx - 21, cy - 20, 3);
    else if (!strcmp(w, "TRUHE")) bild_gross(&D_TRUHE, cx - 24, cy - 15, 2);
    else if (!strcmp(w, "SCHNEEMANN")) bild_gross(&D_SCHNEEMANN, cx - 16, cy - 22, 2);
    else if (!strcmp(w, "SCHLITTEN")) { rechteck(cx - 24, cy, 48, 6, F_HOLZ); rechteck(cx - 24, cy, 48, 2, F_WEISS); rechteck(cx - 20, cy + 6, 3, 6, F_GRAU); rechteck(cx + 17, cy + 6, 3, 6, F_GRAU); rechteck(cx - 28, cy + 12, 54, 2, F_GRAU); rechteck(cx + 24, cy + 6, 3, 8, F_GRAU); }
    else if (!strcmp(w, "EIS")) { rechteck(cx - 6, cy - 2, 12, 24, F_ORANGE); kreis(cx, cy - 8, 10, F_ROSA); kreis(cx, cy - 16, 7, F_WEISS); }
    else if (!strcmp(w, "MUND")) { kreis(cx, cy, 20, F_HAUT); rechteck(cx - 10, cy + 4, 20, 4, F_MUND); px(cx - 7, cy - 6, F_LINIE); px(cx + 7, cy - 6, F_LINIE); rechteck(cx - 8, cy - 7, 2, 2, F_LINIE); rechteck(cx + 6, cy - 7, 2, 2, F_LINIE); }
    else if (!strcmp(w, "SCHNEE")) { int i; for (i = 0; i < 9; i++) { int x = cx - 24 + (i * 17) % 48, y = cy - 20 + (i * 11) % 40; linie(x - 4, y, x + 4, y, F_WEISS); linie(x, y - 4, x, y + 4, F_WEISS); linie(x - 3, y - 3, x + 3, y + 3, F_WEISS); linie(x - 3, y + 3, x + 3, y - 3, F_WEISS); } }
}

static void puzzle_teil(int t, int x0, int y0, int gross)
{
    int n = r_teile, ts = PB / n, tx = (t % n) * ts, ty = (t / n) * ts, i, j, r = r_rot[t];
    for (j = 0; j < ts; j++)
        for (i = 0; i < ts; i++) {
            int si, sj;
            switch (r) {
            case 0: si = i; sj = j; break;
            case 1: si = j; sj = ts - 1 - i; break;
            case 2: si = ts - 1 - i; sj = ts - 1 - j; break;
            default: si = ts - 1 - j; sj = i; break;
            }
            px(x0 + i, y0 + j, r_bild[(ty + sj) * PB + tx + si]);
        }
    (void)gross;
}

/* Bild fuer eine Memory-Karte */
static void memory_bild(int b, int cx, int cy)
{
    static const Bild *const bilder[8] = {&D_STERN, &D_HERZ, &D_PINGUIN, &D_KRONE, &D_TASSE, &D_TRUHE, &D_SCHNEEMANN, &D_KOPF};
    const Bild *p = bilder[b & 7];
    int sk = (p->w <= 14 && p->h <= 14) ? 2 : 1;
    bild_gross(p, cx - p->w * sk / 2, cy - p->h * sk / 2, sk);
}
static int alt_links_rechts_bewegt(void) { return alt.links || alt.rechts; }
/* Sternenfang: draussen in der Nacht */
static void fang_zeichnen(void)
{
    int i;
    float alt = kam;
    kam = tick_nr * 0.2f;
    welt_nacht();
    kam = alt;
    for (i = 0; i < FANG_N; i++) {
        int x = (int)f_ding[i].x, y = (int)f_ding[i].y;
        if (f_ding[i].typ == 1) bild_gross(&D_STERN, x - 9, y - 10, 2);
        else if (f_ding[i].typ == 3) bild_gross(&D_HERZ, x - 9, y - 8, 2);
        else if (f_ding[i].typ == 2) {
            int k;
            for (k = 0; k < 16; k++) rechteck(x - (16 - k) / 4, y - 16 + k, 2 * ((16 - k) / 4) + 1, 1, k < 3 ? F_WEISS : F_EIS1);
        }
    }
    {   /* Merle mit Korb (Tasse als Sternenkorb) */
        const Bild *b = f_autsch ? &M_AUTSCH : (((tick_nr / 8) & 1) && (alt_links_rechts_bewegt()) ? &M_LAUF1 : &M_LAUF2);
        int x = (int)f_x;
        if (!(f_autsch && (f_autsch / 4) & 1)) {
            bild_gross(b, x - b->w, 186 - b->h * 2, 2);
            rechteck(x - 14, 110, 28, 3, F_HOLZ); rechteck(x - 12, 113, 24, 7, F_HOLZ2); rechteck(x - 15, 120, 3, 6, F_HAUT); rechteck(x + 12, 120, 3, 6, F_HAUT);
        }
    }
    pino_buehne(292, 186, pino_satz != -1, sprecher_mund);
}
/* Melodie: vier Eisglocken in Pfeilrichtung */
static void glocke_zeichnen(int i, int cx, int cy)
{
    static const int farben[4] = {F_TUERKIS, F_JACKEP, F_GELB, F_GRUEN};
    static const char *const pfeil[4] = {"↑", "→", "↓", "←"};
    int an = s_licht == i, r = an ? 20 : 17, k;
    if (an) fkreis(cx, cy, r + 5, F_WEISS);
    fkreis(cx, cy, r + 1, F_LINIE);
    fkreis(cx, cy, r, an ? F_WEISS : farben[i]);
    fkreis(cx - 5, cy - 5, r / 3, an ? farben[i] : F_WEISS);
    for (k = 0; k < 4 && an; k++) px(cx + (int)(cosf(k * 1.57f + tick_nr * 0.2f) * (r + 9)), cy + (int)(sinf(k * 1.57f + tick_nr * 0.2f) * (r + 9)), F_GELB);
    text(cx - 8, cy - 8, pfeil[i], F_LINIE, 2);
}

static void raetsel_zeichnen(void)
{
    static const char *const titel[6] = {"Rechenhütte", "Wörterhütte", "Puzzlehütte", "Memory", "Sternenfang", "Pinos Melodie"};
    char s[48];
    int i;
    if (r_art == R_FANG) fang_zeichnen(); else huette();
    if (pino_satz >= 0) { sprechblase(saetze[pino_satz].text, 1, r_art == R_FANG ? 292 : 280, 0); text(4, 186, "Enter = weiter", F_WEISS, 1); return; }
    text_mitte(4, titel[r_art], F_GELB, 2);
    if (r_art == R_MEMORY) {
        int sp = m_spalten, zeilen = (m_n + sp - 1) / sp, gross = m_n <= 6, cw = gross ? 46 : 34, ch = gross ? 42 : 30, gx = gross ? 8 : 4;
        int x0 = (W - sp * (cw + gx)) / 2, y0 = gross ? 50 : 34 + (4 - zeilen) * 8;
        for (i = 0; i < m_n; i++) {
            int x = x0 + (i % sp) * (cw + gx), y = y0 + (i / sp) * (ch + 4);
            if (m_status[i]) {
                r_karte(x, y, cw, ch, m_status[i] == 2 ? F_GRUEN : F_WEISS);
                memory_bild(m_bild[i], x + cw / 2, y + ch / 2);
            } else {
                r_karte(x, y, cw, ch, F_BLAU);
                linie(x + cw / 2 - 6, y + ch / 2, x + cw / 2 + 6, y + ch / 2, F_EIS1);
                linie(x + cw / 2, y + ch / 2 - 6, x + cw / 2, y + ch / 2 + 6, F_EIS1);
                linie(x + cw / 2 - 4, y + ch / 2 - 4, x + cw / 2 + 4, y + ch / 2 + 4, F_EIS1);
                linie(x + cw / 2 - 4, y + ch / 2 + 4, x + cw / 2 + 4, y + ch / 2 - 4, F_EIS1);
            }
            if (i == m_cur && !r_gut) {
                int c = (tick_nr / 8) & 1 ? F_GELB : F_JACKEP;
                rechteck(x - 2, y - 2, cw + 4, 2, c); rechteck(x - 2, y + ch, cw + 4, 2, c);
                rechteck(x - 2, y - 2, 2, ch + 4, c); rechteck(x + cw, y - 2, 2, ch + 4, c);
            }
        }
        sprintf(s, "Paare: %d von %d", m_gefunden, m_n / 2);
        text_mitte(170, s, F_SCHNEE2, 1);
        text_mitte(184, "Pfeile + Enter = umdrehen", F_SCHNEE2, 1);
    } else if (r_art == R_FANG) {
        int bw = 150;
        sprintf(s, "%d von %d", f_gefangen, f_ziel);
        bild(&D_STERN, 104, 30);
        text(118, 28, s, F_GELB, 1);
        rechteck(85 - 1, 44, bw + 2, 5, F_LINIE);
        rechteck(85, 45, bw * f_gefangen / f_ziel, 3, F_GELB);
        if (r_timer < 200) text_mitte(184, "← → laufen, Sterne fangen!", F_WEISS, 1);
    } else if (r_art == R_MELODIE) {
        glocke_zeichnen(0, 160, 58);
        glocke_zeichnen(1, 212, 98);
        glocke_zeichnen(2, 160, 138);
        glocke_zeichnen(3, 108, 98);
        for (i = 0; i < s_ziel; i++) {   /* Fortschritt: wie viele Toene schon */
            int x = 160 - s_ziel * 7 + i * 14;
            if (i < s_len) bild(&D_STERN, x - 4, 30); else bild_farbe(&D_STERN, x - 4, 30, F_HOLZ2);
        }
        text_mitte(184, s_phase == 0 ? "Hör gut zu ..." : "Du bist dran!  Pfeile = Glocken  Enter = nochmal", s_phase == 0 ? F_GELB : F_WEISS, 1);
    }
    if (r_art < R_PUZZLE) { sprintf(s, "Aufgabe %d von %d", r_nr + 1 > r_anzahl ? r_anzahl : r_nr + 1, r_anzahl); text_mitte(36, s, F_SCHNEE2, 1); }

    if (r_art == R_RECHNEN) {
        r_karte(56, 54, 196, 70, F_DUNKEL);
        if (r_loesung <= 10 && r_a <= 10) {
            /* Bildchen zum Zaehlen */
            int n = r_a + (r_minus ? 0 : r_b), x = 154 - n * 9;
            for (i = 0; i < n; i++) {
                int xx = x + i * 18 + (i >= r_a ? 8 : 0);
                if (r_minus && i >= r_a - r_b) bild_farbe(&D_STERN, xx, 60, F_GRAU);
                else bild(&D_STERN, xx, 60);
            }
        }
        sprintf(s, "%d %c %d = %s", r_a, r_minus ? '-' : '+', r_b, r_eingabe >= 0 ? "" : "?");
        if (r_eingabe >= 0) { char t[16]; sprintf(t, "%d", r_eingabe); strcat(s, t); }
        text_mitte(80, s, F_WEISS, 2);
        for (i = 0; i < 3; i++) {
            int x = 70 + i * 62, c = r_opt_falsch[i] ? F_GRAU2 : (i == r_wahl ? F_JACKEP : F_BLAU);
            r_karte(x, 132, 48, 36, c);
            sprintf(s, "%d", r_opt[i]);
            text(x + 24 - textbreite(s, 2) / 2, 134, s, r_opt_falsch[i] ? F_GRAU : F_WEISS, 2);
        }
        text_mitte(184, "← → wählen  Enter = antworten", F_SCHNEE2, 1);
    } else if (r_art >= R_MEMORY) {
        /* oben gezeichnet */
    } else if (r_art == R_WORT) {
        int n = (int)strlen(r_wort), x0 = (W - n * 20) / 2;
        r_karte(110, 50, 100, 70, F_DUNKEL);
        wort_bild(r_wort, 160, 84);
        for (i = 0; i < n; i++) {
            int x = x0 + i * 20;
            rechteck(x + 2, 146, 16, 2, F_WEISS);
            if (i < r_pos) { char t[2] = {r_wort[i], 0}; text(x + 2, 124, t, F_GELB, 2); }
            else if (i == r_pos && r_fehler >= 2 && (tick_nr / 15) & 1) { char t[2] = {r_wort[i], 0}; text(x + 2, 124, t, F_SCHNEE3, 2); }
            else if (i == r_pos && (tick_nr / 20) & 1) rechteck(x + 2, 140, 16, 3, F_JACKEP);
        }
        {
            int sx0 = (W - r_salat_n * 22) / 2;
            for (i = 0; i < r_salat_n; i++) {
                char t[2] = {r_salat[i], 0};
                int x = sx0 + i * 22;
                if (r_salat_weg[i]) continue;
                r_karte(x, 156, 18, 22, i == r_salat_wahl ? F_JACKEP : F_BLAU);
                text(x + 5, 159, t, F_WEISS, 1);
            }
        }
        text_mitte(184, "Tippe das Wort  oder  ← → Enter", F_SCHNEE2, 1);
    } else {
        int n = r_teile, ts = PB / n, x0 = 74, y0 = 40;
        rechteck(x0 - 3, y0 - 3, PB + 6, PB + 6, F_LINIE);
        for (i = 0; i < n * n; i++) puzzle_teil(i, x0 + (i % n) * ts, y0 + (i / n) * ts, 1);
        if (!r_gut) {
            for (i = 1; i < n; i++) { rechteck(x0 + i * ts, y0, 1, PB, F_LINIE); rechteck(x0, y0 + i * ts, PB, 1, F_LINIE); }
            {
                int cx = x0 + (r_cur % n) * ts, cy = y0 + (r_cur / n) * ts, c = (tick_nr / 8) & 1 ? F_GELB : F_JACKEP;
                rechteck(cx, cy, ts, 2, c); rechteck(cx, cy + ts - 2, ts, 2, c);
                rechteck(cx, cy, 2, ts, c); rechteck(cx + ts - 2, cy, 2, ts, c);
            }
            /* kleine Vorlage */
            text(205, 110, "Vorlage", F_WEISS, 1);
            {
                int x, y;
                rechteck(216, 75, 32, 32, F_LINIE);
                for (y = 0; y < 30; y++) for (x = 0; x < 30; x++) px(217 + x, 76 + y, r_bild[(y * 4) * PB + x * 4]);
            }
            text_mitte(166, "Pfeile = Teil wählen", F_SCHNEE2, 1);
            text_mitte(182, "Enter = Teil drehen", F_SCHNEE2, 1);
        }
    }
    if (r_meldung) {
        int w = textbreite(r_meldung, 1) + 16;
        r_karte((W - w) / 2, 104, w, 22, r_gut ? F_GRUEN : F_ORANGE);
        text_mitte(107, r_meldung, F_WEISS, 1);
    }
}

/* Autopilot fuer Tests */
static void raetsel_auto(Eingabe *e)
{
    if (pino_satz >= 0) { if (pino_timer > 100 && pino_timer % 20 == 0) e->ok = 1; return; }
    if (r_art == R_FANG) {   /* zum naechsten Stern laufen, Zapfen meiden */
        int i, beste = -1;
        for (i = 0; i < FANG_N; i++) if (f_ding[i].typ && f_ding[i].typ != 2 && (beste < 0 || f_ding[i].y > f_ding[beste].y)) beste = i;
        if (beste >= 0) { if (f_ding[beste].x < f_x - 4) e->links = 1; else if (f_ding[beste].x > f_x + 4) e->rechts = 1; }
        return;
    }
    if (r_timer < 30 || r_meldung_zeit > 0 || tick_nr % 12) return;
    if (r_art == R_RECHNEN) {
        int i;
        for (i = 0; i < 3; i++) if (r_opt[i] == r_loesung) break;
        if (r_nr == 0 && r_timer < 60) { e->ok = 1; return; }     /* einmal absichtlich daneben */
        if (r_wahl < i) e->rechts = 1; else if (r_wahl > i) e->links = 1; else e->ok = 1;
    } else if (r_art == R_WORT) {
        e->zeichen = r_wort[r_pos];
    } else if (r_art == R_MEMORY) {
        int i, ziel = -1, sp = m_spalten;
        if (m_warte) return;
        if (m_erste < 0) { for (i = 0; i < m_n; i++) if (m_status[i] == 0) { ziel = i; break; } }
        else for (i = 0; i < m_n; i++) if (m_status[i] == 0 && m_bild[i] == m_bild[m_erste]) { ziel = i; break; }
        if (ziel < 0) return;
        if (m_cur % sp < ziel % sp) e->rechts = 1;
        else if (m_cur % sp > ziel % sp) e->links = 1;
        else if (m_cur / sp < ziel / sp) e->runter = 1;
        else if (m_cur / sp > ziel / sp) e->hoch = 1;
        else e->ok = 1;
    } else if (r_art == R_MELODIE) {
        static const int dir[4] = {0, 1, 2, 3};
        if (s_phase != 1) return;
        switch (dir[s_folge[s_pos]]) { case 0: e->hoch = 1; break; case 1: e->rechts = 1; break; case 2: e->runter = 1; break; default: e->links = 1; }
    } else {
        int i, n = r_teile;
        for (i = 0; i < n * n; i++) if (r_rot[i]) break;
        if (i >= n * n) return;
        if (r_cur % n < i % n) e->rechts = 1;
        else if (r_cur % n > i % n) e->links = 1;
        else if (r_cur / n < i / n) e->runter = 1;
        else if (r_cur / n > i / n) e->hoch = 1;
        else e->ok = 1;
    }
}

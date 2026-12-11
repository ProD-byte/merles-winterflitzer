/* Merles Winterflitzer – Bestenliste mit 9 Plaetzen (wird in spiel.c eingebunden).
   Wer am Ende genug Sterne hat, traegt seinen Namen ein; der schlechteste Eintrag faellt dann heraus.
   Gespeichert in BESTE.DAT. */

#define BESTE_N 9
#define NAME_MAX 8
typedef struct { char name[20]; int sterne, stufe; } Bester;
static Bester beste[BESTE_N];
static int beste_n;
static int beste_neu = -1;
/* name_ein steht in spiel.c */
static int name_zeichen, name_cur;
/* Buchstabenfeld fuer Pfeiltasten / Joystick: 8 Spalten, 4 Reihen */
static const char *const FELD[32] = {
    "A", "B", "C", "D", "E", "F", "G", "H",
    "I", "J", "K", "L", "M", "N", "O", "P",
    "Q", "R", "S", "T", "U", "V", "W", "X",
    "Y", "Z", "Ä", "Ö", "Ü", "-", "←", "OK"};
#define FELD_LOESCHEN 30
#define FELD_OK 31

static void beste_laden(void)
{
    FILE *f = fopen("BESTE.DAT", "rb");
    int i;
    beste_n = 0;
    if (!f) return;
    if (fread(&beste_n, sizeof beste_n, 1, f) != 1 || beste_n < 0 || beste_n > BESTE_N) beste_n = 0;
    if (beste_n && fread(beste, sizeof beste[0], (size_t)beste_n, f) != (size_t)beste_n) beste_n = 0;
    fclose(f);
    for (i = 0; i < beste_n; i++) {
        beste[i].name[sizeof beste[i].name - 1] = 0;
        if (beste[i].sterne < 0 || beste[i].sterne > 99999) beste[i].sterne = 0;
        if (beste[i].stufe < 0 || beste[i].stufe > 2) beste[i].stufe = 0;
    }
}
static void beste_speichern(void)
{
    FILE *f = fopen("BESTE.DAT", "wb");
    if (!f) return;
    fwrite(&beste_n, sizeof beste_n, 1, f);
    fwrite(beste, sizeof beste[0], (size_t)beste_n, f);
    fclose(f);
}
/* kommt man mit so vielen Sternen in die Liste? */
static int beste_platz(int s) { return s > 0 && (beste_n < BESTE_N || s > beste[BESTE_N - 1].sterne); }
static void beste_eintragen(const char *name, int s, int st)
{
    int i, p = beste_n < BESTE_N ? beste_n : BESTE_N - 1;
    for (i = 0; i < beste_n && i < BESTE_N; i++) if (s > beste[i].sterne) { p = i; break; }
    if (beste_n < BESTE_N) beste_n++;
    for (i = beste_n - 1; i > p; i--) beste[i] = beste[i - 1];
    memset(&beste[p], 0, sizeof beste[p]);
    snprintf(beste[p].name, sizeof beste[p].name, "%s", name);
    beste[p].sterne = s; beste[p].stufe = st;
    beste_neu = p;
    beste_speichern();
}

/* ---------- Namen eingeben ---------- */
static void name_start(void)
{
    strcpy(name_ein, "MERLE"); name_zeichen = 5; name_cur = FELD_OK;
}
static void name_anhaengen(const char *z)
{
    if (name_zeichen >= NAME_MAX || strlen(name_ein) + strlen(z) >= sizeof name_ein) return;
    strcat(name_ein, z); name_zeichen++;
}
static void name_loeschen(void)
{
    int n = (int)strlen(name_ein);
    if (!n) return;
    n--;
    while (n > 0 && ((unsigned char)name_ein[n] & 0xC0) == 0x80) n--;   /* Umlaut = 2 Bytes */
    name_ein[n] = 0; name_zeichen--;
}
/* gibt 1 zurueck, wenn der Name fertig ist */
static int name_tick(const Eingabe *e, int ok_neu)
{
    if (gedrueckt(e->links, alt.links)) { name_cur = (name_cur + 31) % 32; ton(T_KLICK); }
    if (gedrueckt(e->rechts, alt.rechts)) { name_cur = (name_cur + 1) % 32; ton(T_KLICK); }
    if (gedrueckt(e->hoch, alt.hoch)) { name_cur = (name_cur + 24) % 32; ton(T_KLICK); }
    if (gedrueckt(e->runter, alt.runter)) { name_cur = (name_cur + 8) % 32; ton(T_KLICK); }
    if (e->zeichen >= 'A' && e->zeichen <= 'Z') {          /* direkt auf der Tastatur getippt */
        char z[2]; z[0] = (char)e->zeichen; z[1] = 0;
        name_anhaengen(z); name_cur = FELD_OK; ton(T_KLICK);
    }
    if (e->zeichen == 8) { name_loeschen(); ton(T_KLICK); }
    if (ok_neu) {
        if (name_cur == FELD_OK) {
            if (!name_zeichen) { ton(T_AUTSCH); return 0; }
            ton(T_TRUHE);
            return 1;
        }
        if (name_cur == FELD_LOESCHEN) name_loeschen();
        else name_anhaengen(FELD[name_cur]);
        ton(T_SPRUNG);
    }
    return 0;
}
static void name_zeichnen(void)
{
    char s[48];
    int i, nb, x0;
    welt_nacht();
    teilchen_zeichnen();
    flocken(0.3f, F_WEISS, F_SCHNEE3);
    text_mitte(8, "Bestenliste", P_GOLD + 6, 2);
    sprintf(s, "%d Sterne! Wie heißt du?", sterne);
    text_mitte(34, s, F_WEISS, 1);
    /* Namensfeld */
    rechteck(80, 50, 160, 24, F_LINIE);
    rechteck(82, 52, 156, 20, F_WEISS);
    nb = textbreite(name_ein, 2);
    x0 = 160 - nb / 2;
    text_roh(x0, 54, name_ein, F_JACKEP, 2);
    if ((tick_nr / 15) & 1) rechteck(x0 + nb + 2, 54, 3, 16, F_JACKEP);
    /* Buchstabenfeld */
    for (i = 0; i < 32; i++) {
        int x = 40 + (i % 8) * 31, y = 86 + (i / 8) * 22, w = i == FELD_OK ? 28 : 26;
        int an = i == name_cur;
        rechteck(x, y, w, 18, an ? P_GOLD + 6 : F_BLAU);
        rechteck(x + 1, y + 1, w - 2, 16, an ? P_GOLD + 7 : P_HIMMEL + 30);
        text(x + w / 2 - textbreite(FELD[i], 1) / 2, y + 5, FELD[i], an ? F_LINIE : F_WEISS, 1);
    }
    text_mitte(184, "Pfeile + Enter   oder tippen", F_SCHNEE2, 1);
}

/* ---------- Bestenliste anzeigen ---------- */
static void beste_zeichnen(void)
{
    static const char *const stufen[3] = {"Leicht", "Mittel", "Schwer"};
    char s[48];
    int i;
    welt_nacht();
    teilchen_zeichnen();
    flocken(0.3f, F_WEISS, F_SCHNEE3);
    text_mitte(6, "Bestenliste", P_GOLD + 6, 2);
    rechteck(26, 30, 268, 150, F_LINIE);
    rechteck(28, 32, 264, 146, P_HIMMEL + 8);
    if (!beste_n) text_mitte(96, "Noch niemand eingetragen.", F_WEISS, 1);
    for (i = 0; i < beste_n; i++) {
        int y = 38 + i * 15, neu = i == beste_neu, c = neu ? ((tick_nr / 10) & 1 ? F_GELB : P_GOLD + 7) : (i == 0 ? P_GOLD + 6 : F_WEISS);
        if (neu) rechteck(30, y - 3, 260, 14, P_HIMMEL + 22);
        sprintf(s, "%d.", i + 1);
        text(36, y, s, c, 1);
        text_roh(62, y, beste[i].name, c, 1);
        bild(&D_STERN, 172, y - 1);
        sprintf(s, "%d", beste[i].sterne);
        text(186, y, s, c, 1);
        text(232, y, stufen[beste[i].stufe], i == beste_neu ? c : F_SCHNEE3, 1);
        if (i == 0) bild(&D_KRONE, 8, y - 1);
    }
    text_mitte(184, "Enter = weiter", F_SCHNEE2, 1);
}

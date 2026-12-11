/* Merles Winterflitzer – Schnittstelle zwischen Spiel und Plattform (DOS / PC-Vorschau) */
#ifndef SPIEL_H
#define SPIEL_H

#define W 320
#define H 200
#define RATE 22222          /* Sound-Blaster-Zeitkonstante 211 */
#define TICKS 60            /* Spiellogik-Takt pro Sekunde */

extern unsigned char fb[W * H];
extern unsigned char pal[768];
extern int pal_hell;
extern int test_aus;                    /* Helligkeit fuer Ueberblendungen, 64 = normal */

typedef struct {
    unsigned char links, rechts, hoch, runter, ok, zurueck;
    int zeichen;                        /* getippter Buchstabe A-Z, Ziffer, 8 = Loeschen, sonst 0 */
} Eingabe;

void spiel_init(void);
int spiel_tick(const Eingabe *e);       /* ein Logikschritt (1/60 s); 0 = Programm beenden */
void spiel_zeichnen(void);

/* vom Spiel aufgerufen, von der Plattform umgesetzt */
void ton(int nr);
void musik_lautstaerke(int prozent);
void musik_wahl(int nr);          /* 0 = MUSIK.RAW, 1..9 = MUSIKn.RAW */
int stimme_spielen(int nr);             /* spielt SPRnn.RAW; 1 = Aufnahme gefunden */
void stimme_stop(void);
long stimme_pos(void);                  /* gerade hoerbare Stelle in Samples, -1 = Stimme fertig/aus */

extern int spiel_auto;                  /* 1 = Autopilot (Tests, Vorschau) */
extern int spiel_zustand_nr;            /* fuer Tests: aktueller Zustand */
extern int spiel_strecke_nr;
extern int spiel_treffer, spiel_treffer_typ;
extern float spiel_treffer_x;
void spiel_debug_start(int n);   /* 0..2 = Strecke, 3 = Schatzrunde */
#endif

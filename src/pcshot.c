/* Merles Winterflitzer – PC-Vorschau (nur zum Entwickeln, MinGW).
   pcshot ordner tick1 tick2 ...   -> spielt mit Autopilot und speichert ordner/t<tick>.bmp
   Gibt bei jedem Zustandswechsel eine Zeile aus. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spiel.h"

void ton(int nr) { (void)nr; }
void musik_lautstaerke(int p) { (void)p; }
int pc_musik = -1;
void musik_wahl(int nr) { if (nr != pc_musik) { pc_musik = nr; printf("  musik %d\n", nr); } }
int stimme_spielen(int nr) { (void)nr; return 0; }
void stimme_stop(void) { }
long stimme_pos(void) { return -1; }

static void put16(FILE *f, int v) { fputc(v & 255, f); fputc(v >> 8, f); }
static void put32(FILE *f, long v) { put16(f, v & 0xFFFF); put16(f, (v >> 16) & 0xFFFF); }

static void write_bmp(const char *name)
{
    FILE *f = fopen(name, "wb");
    int i, y;
    if (!f) { perror(name); exit(1); }
    fputs("BM", f); put32(f, 14 + 40 + 1024 + W * H); put32(f, 0); put32(f, 14 + 40 + 1024);
    put32(f, 40); put32(f, W); put32(f, H); put16(f, 1); put16(f, 8); put32(f, 0); put32(f, W * H);
    put32(f, 2835); put32(f, 2835); put32(f, 256); put32(f, 0);
    for (i = 0; i < 256; i++) {
        fputc(pal[i * 3 + 2] * 255 / 63, f); fputc(pal[i * 3 + 1] * 255 / 63, f);
        fputc(pal[i * 3] * 255 / 63, f); fputc(0, f);
    }
    for (y = H - 1; y >= 0; y--) fwrite(fb + y * W, 1, W, f);
    fclose(f);
}

#include <signal.h>
static void absturz(int sig) { fprintf(stderr, "\nABSTURZ\n"); exit(3); }
int main(int argc, char **argv)
{
    int alle = 0;
    signal(SIGSEGV, absturz);
    Eingabe e;
    long t, maxt = 0;
    int i, z = -1, s = -1, tr = 0, start = -1;
    if (argc == 3 && !strcmp(argv[1], "-cover")) { extern void spiel_cover(void); spiel_init(); spiel_cover(); write_bmp(argv[2]); return 0; }
    if (argc == 3 && !strcmp(argv[1], "-schachtel")) { extern void spiel_schachtel(void); spiel_init(); spiel_schachtel(); write_bmp(argv[2]); return 0; }
    if (argc == 3 && !strcmp(argv[1], "-hoch")) { extern void spiel_cover_hoch(void); spiel_init(); spiel_cover_hoch(); write_bmp(argv[2]); return 0; }
    if (argc > 1 && !strcmp(argv[1], "-alle")) { alle = 1; argv++; argc--; }   /* jeden Tick zeichnen wie unter DOS */
    if (argc > 2 && !strcmp(argv[1], "-start")) { start = atoi(argv[2]); argv += 2; argc -= 2; }
    if (argc < 3) { fprintf(stderr, "pcshot ordner tick...\n"); return 1; }
    for (i = 2; i < argc; i++) if (atol(argv[i]) > maxt) maxt = atol(argv[i]);
    memset(&e, 0, sizeof e);
    spiel_auto = 1;
    spiel_init();
    if (start >= 0) spiel_debug_start(start);
    for (t = 0; t <= maxt; t++) {
        if (!spiel_tick(&e)) { printf("Ende bei %ld\n", t); break; }
        if (spiel_zustand_nr != z || spiel_strecke_nr != s) {
            z = spiel_zustand_nr; s = spiel_strecke_nr;
            printf("t=%ld zustand=%d strecke=%d\n", t, z, s);
        }
        if (spiel_treffer != tr) { tr = spiel_treffer; printf("  Treffer t=%ld strecke=%d typ=%d abstand=%.0f\n", t, spiel_strecke_nr, spiel_treffer_typ, spiel_treffer_x); }
        if (alle) { fprintf(stderr, "\r%ld ", t); spiel_zeichnen(); }
        for (i = 2; i < argc; i++)
            if (atol(argv[i]) == t) {
                char n[256];
                spiel_zeichnen();
                sprintf(n, "%s/t%ld.bmp", argv[1], t);
                write_bmp(n);
            }
    }
    return 0;
}

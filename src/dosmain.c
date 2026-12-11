/* Merles Winterflitzer – DOS-Plattform (DJGPP): VGA Mode 13h, Sound Blaster 8 Bit per Auto-Init-DMA
   mit eigenem Mischer (Musik-Schleife + Geraeusche), Tastatur-Interrupt, Joystick/Gamepad (Port 201h).
   Aufruf: MERLE [-nosound] [-nojoy] [-auto] [-dauer ticks] [-bild tick]... [-log] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <pc.h>
#include <dos.h>
#include <dpmi.h>
#include <go32.h>
#include <crt0.h>
#include <time.h>
#include <sys/nearptr.h>
#include <sys/movedata.h>
#include "spiel.h"
#include "gen_sfx.h"

int _crt0_startup_flags = _CRT0_FLAG_LOCK_MEMORY | _CRT0_FLAG_NEARPTR;

/* ---------- Mischer ---------- */
static signed char *musik;
static long musik_len, mpos;
static int musik_faktor = 100;           /* 0..256, 100 = leise */
#define SFX_FAKTOR 170
#define KAN 4
static struct { const signed char *d; int len, pos; } kan[KAN];

void musik_lautstaerke(int p) { musik_faktor = p; }
void ton(int nr)
{
    int i, best = 0;
    if (nr < 0 || nr >= T_ANZAHL) return;
    for (i = 0; i < KAN; i++) {
        if (!kan[i].d) { best = i; break; }
        if (kan[i].pos > kan[best].pos) best = i;
    }
    kan[best].d = sfx_daten[nr]; kan[best].len = sfx_laenge[nr]; kan[best].pos = 0;
}
/* Stimme (Sprachaufnahme SPRnn.RAW) */
static signed char *stimme;
static long stimme_len, stimme_p, stimme_latenz;  /* Samples bis zum Hoerbarwerden */
static uclock_t stimme_uhr;
static int sb_ok;
static long filled;
static long play_pos(void);
int stimme_spielen(int nr)
{
    char name[16];
    FILE *f;
    long n;
    signed char *d;
    sprintf(name, "SPR%02d.RAW", nr);
    if ((f = fopen(name, "rb")) == NULL) return 0;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    d = n > 0 ? (signed char *)malloc((size_t)n) : NULL;
    if (!d) { fclose(f); return 0; }
    n = (long)fread(d, 1, (size_t)n, f);
    fclose(f);
    disable();
    if (stimme) free(stimme);
    stimme = d; stimme_len = n; stimme_p = 0;
    stimme_latenz = sb_ok ? filled - play_pos() : 0;
    enable();
    stimme_uhr = uclock();
    return 1;
}
void stimme_stop(void) { stimme_len = 0; }
long stimme_pos(void)
{
    long p;
    if (stimme_len <= 0 && !stimme) return -1;
    /* nach der Uhr (robust gegen Ruckler), abzueglich der Vorlaufzeit des Puffers */
    p = (long)((double)(uclock() - stimme_uhr) * RATE / UCLOCKS_PER_SEC) - stimme_latenz;
    if (p < 0) p = 0;
    if (p >= stimme_len) return -1;
    return p;
}
static int mische(void)
{
    int s = 0, i;
    if (musik) { s = musik[mpos] * (stimme_p < stimme_len ? musik_faktor / 3 : musik_faktor); if (++mpos >= musik_len) mpos = 0; }
    if (stimme_p < stimme_len) s += stimme[stimme_p++] * 230;
    for (i = 0; i < KAN; i++)
        if (kan[i].d) {
            s += kan[i].d[kan[i].pos] * SFX_FAKTOR;
            if (++kan[i].pos >= kan[i].len) kan[i].d = NULL;
        }
    s >>= 8;
    if (s > 127) s = 127;
    if (s < -127) s = -127;
    return s + 128;
}

/* ---------- Sound Blaster ---------- */
#define BUF 16384
#define VORLAUF 2400                      /* ~110 ms voraus mischen */
static int sb_base = 0x220, sb_irq = 5, sb_dma = 1;
static unsigned long dma_phys;
static int dos_sel;
static _go32_dpmi_seginfo old_isr, new_isr;
static long wraps;
static int lastoff;

static void dsp_write(int v)
{
    int n = 65535;
    while ((inportb(sb_base + 0xC) & 0x80) && --n) ;
    outportb(sb_base + 0xC, v);
}
static int dsp_reset(void)
{
    int i;
    outportb(sb_base + 6, 1);
    for (i = 0; i < 100; i++) inportb(sb_base + 6);
    outportb(sb_base + 6, 0);
    for (i = 0; i < 20000; i++)
        if ((inportb(sb_base + 0xE) & 0x80) && inportb(sb_base + 0xA) == 0xAA) return 1;
    return 0;
}
static void parse_blaster(void)
{
    const char *s = getenv("BLASTER");
    if (!s) return;
    while (*s) {
        int c = toupper((unsigned char)*s);
        if (c == 'A') sb_base = (int)strtol(s + 1, NULL, 16);
        else if (c == 'I') sb_irq = atoi(s + 1);
        else if (c == 'D') sb_dma = atoi(s + 1);
        while (*s && *s != ' ') s++;
        while (*s == ' ') s++;
    }
}
static void sb_isr(void)
{
    inportb(sb_base + 0xE);
    if (sb_irq > 7) outportb(0xA0, 0x20);
    outportb(0x20, 0x20);
}
static int irq_vec(void) { return sb_irq < 8 ? 8 + sb_irq : 0x70 + sb_irq - 8; }
static void pic_mask(int on)
{
    int port = sb_irq < 8 ? 0x21 : 0xA1, bit = 1 << (sb_irq & 7);
    outportb(port, on ? (inportb(port) | bit) : (inportb(port) & ~bit));
}
static const int dma_addr[4] = {0x00, 0x02, 0x04, 0x06};
static const int dma_cnt[4] = {0x01, 0x03, 0x05, 0x07};
static const int dma_page[4] = {0x87, 0x83, 0x81, 0x82};

static int dma_offset(void)
{
    int a, b, n = 0;
    do {
        outportb(0x0C, 0);
        a = inportb(dma_cnt[sb_dma]); a |= inportb(dma_cnt[sb_dma]) << 8;
        outportb(0x0C, 0);
        b = inportb(dma_cnt[sb_dma]); b |= inportb(dma_cnt[sb_dma]) << 8;
    } while (a != b && ++n < 8);
    if (a == 0xFFFF) return 0;
    return (BUF - (a + 1)) & (BUF - 1);
}
static void fill_to(long target)
{
    unsigned char tmp[2048];
    while (filled < target) {
        long ring = filled & (BUF - 1);
        long n = target - filled, i;
        if (n > BUF - ring) n = BUF - ring;
        if (n > (long)sizeof tmp) n = sizeof tmp;
        for (i = 0; i < n; i++) tmp[i] = mische();
        dosmemput(tmp, n, dma_phys + ring);
        filled += n;
    }
}
static long play_pos(void)
{
    int off = dma_offset();
    if (off < lastoff) wraps++;
    lastoff = off;
    return wraps * BUF + off;
}
static int sb_start(void)
{
    int seg, i;
    unsigned long phys;
    unsigned char stille[256];
    parse_blaster();
    if (!dsp_reset()) return 0;
    seg = __dpmi_allocate_dos_memory(65536 / 16, &dos_sel);
    if (seg == -1) return 0;
    phys = (unsigned long)seg * 16;
    if ((phys >> 16) != ((phys + BUF - 1) >> 16)) phys = (phys + 0xFFFF) & ~0xFFFFUL;
    dma_phys = phys;
    memset(stille, 0x80, sizeof stille);
    for (i = 0; i < BUF; i += sizeof stille) dosmemput(stille, sizeof stille, dma_phys + i);
    filled = 0; wraps = 0; lastoff = 0;
    fill_to(VORLAUF);

    _go32_dpmi_get_protected_mode_interrupt_vector(irq_vec(), &old_isr);
    new_isr.pm_offset = (unsigned long)sb_isr;
    new_isr.pm_selector = _go32_my_cs();
    _go32_dpmi_allocate_iret_wrapper(&new_isr);
    _go32_dpmi_set_protected_mode_interrupt_vector(irq_vec(), &new_isr);
    pic_mask(0);

    outportb(0x0A, 4 | sb_dma);
    outportb(0x0C, 0);
    outportb(0x0B, 0x58 | sb_dma);
    outportb(dma_addr[sb_dma], phys & 0xFF);
    outportb(dma_addr[sb_dma], (phys >> 8) & 0xFF);
    outportb(dma_page[sb_dma], (phys >> 16) & 0xFF);
    outportb(dma_cnt[sb_dma], (BUF - 1) & 0xFF);
    outportb(dma_cnt[sb_dma], (BUF - 1) >> 8);
    outportb(0x0A, sb_dma);

    dsp_write(0xD1);
    dsp_write(0x40); dsp_write(211);           /* 22222 Hz */
    dsp_write(0x48);
    dsp_write((BUF / 2 - 1) & 0xFF); dsp_write((BUF / 2 - 1) >> 8);
    dsp_write(0x1C);
    return 1;
}
static void sb_stop(void)
{
    if (!sb_ok) return;
    dsp_write(0xD0); dsp_write(0xDA); dsp_write(0xD3);
    outportb(0x0A, 4 | sb_dma);
    pic_mask(1);
    _go32_dpmi_set_protected_mode_interrupt_vector(irq_vec(), &old_isr);
    _go32_dpmi_free_iret_wrapper(&new_isr);
    __dpmi_free_dos_memory(dos_sel);
    dsp_reset();
}
static void sound_pumpe(void)
{
    if (sb_ok) fill_to(play_pos() + VORLAUF);
}

/* ---------- Tastatur (eigener INT 9) ---------- */
static volatile unsigned char taste[128];
static volatile unsigned char kq[32];
static volatile int kq_kopf, kq_ende;
static int kb_e0;
static _go32_dpmi_seginfo old_kb, new_kb;
static void kb_isr(void)
{
    unsigned char s = inportb(0x60);
    if (s == 0xE0) kb_e0 = 1;
    else if (s != 0xE1) {
        taste[s & 0x7F] = !(s & 0x80);
        if (!(s & 0x80) && !kb_e0) { int n = (kq_ende + 1) & 31; if (n != kq_kopf) { kq[kq_ende] = s; kq_ende = n; } }
        kb_e0 = 0;
    }
    outportb(0x20, 0x20);
}
static void kb_start(void)
{
    _go32_dpmi_get_protected_mode_interrupt_vector(9, &old_kb);
    new_kb.pm_offset = (unsigned long)kb_isr;
    new_kb.pm_selector = _go32_my_cs();
    _go32_dpmi_allocate_iret_wrapper(&new_kb);
    _go32_dpmi_set_protected_mode_interrupt_vector(9, &new_kb);
}
static void kb_stop(void)
{
    __dpmi_regs r;
    _go32_dpmi_set_protected_mode_interrupt_vector(9, &old_kb);
    _go32_dpmi_free_iret_wrapper(&new_kb);
    /* BIOS-Tastaturpuffer leeren */
    for (;;) { memset(&r, 0, sizeof r); r.h.ah = 1; __dpmi_int(0x16, &r); if (r.x.flags & 0x40) break; r.h.ah = 0; __dpmi_int(0x16, &r); }
}

/* ---------- Joystick / Gamepad ---------- */
static int joy_ok, joy_mx, joy_my;
static void joy_lesen(int *x, int *y)
{
    int n = 0, b;
    *x = *y = 0;
    disable();
    outportb(0x201, 0);
    do {
        b = inportb(0x201);
        if (b & 1) (*x)++;
        if (b & 2) (*y)++;
        n++;
    } while ((b & 3) && n < 20000);
    enable();
}
static void joy_start(void)
{
    int x, y;
    joy_lesen(&x, &y);
    joy_ok = (x > 0 && x < 19000 && y > 0 && y < 19000);
    joy_mx = x; joy_my = y;
}

/* Scancode -> Zeichen (deutsche Tastatur: Z und Y getauscht) */
static const char kb_zeichen[0x3A] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0, 0, 8, 0,
    'Q', 'W', 'E', 'R', 'T', 'Z', 'U', 'I', 'O', 'P', 0, 0, 0, 0,
    'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 0, 0, 0, 0, 0,
    'Y', 'X', 'C', 'V', 'B', 'N', 'M', 0, 0, 0, 0, 0, 0, 0,
};
static void eingabe_lesen(Eingabe *e)
{
    memset(e, 0, sizeof *e);
    while (kq_kopf != kq_ende && !e->zeichen) {
        int sc = kq[kq_kopf];
        kq_kopf = (kq_kopf + 1) & 31;
        if (sc < 0x3A) e->zeichen = kb_zeichen[sc];
    }
    e->hoch = taste[0x48];                         /* Pfeil oder Ziffernblock 8 */
    e->runter = taste[0x50];
    e->links = taste[0x4B];
    e->rechts = taste[0x4D];
    e->ok = taste[0x1C] || taste[0x39] || taste[0x52] || taste[0x1D];   /* Enter, Leertaste, Num0, Strg */
    e->zurueck = taste[0x01];
    if (joy_ok) {
        int x, y, b = inportb(0x201);
        joy_lesen(&x, &y);
        if (x < joy_mx / 2) e->links = 1;
        if (x > joy_mx * 3 / 2) e->rechts = 1;
        if (y < joy_my / 2) e->hoch = 1;
        if (y > joy_my * 3 / 2) e->runter = 1;
        if (!(b & 0x10) || !(b & 0x20)) e->ok = 1;
        if (!(b & 0x40)) e->ok = 1;
        if (!(b & 0x80)) e->zurueck = 1;
    }
}

/* ---------- VGA ---------- */
static void set_mode(int m) { __dpmi_regs r; memset(&r, 0, sizeof r); r.x.ax = m; __dpmi_int(0x10, &r); }
static void vsync(void)
{
    while (inportb(0x3DA) & 8) ;
    while (!(inportb(0x3DA) & 8)) ;
}
/* Bild zeigen: ist das Bild rechtzeitig fertig, auf den Bildwechsel warten (kein Flackern).
   Ist es knapp zu spaet, nicht noch einen ganzen Bildwechsel warten (sonst nur halbe Bildrate). */
static uclock_t letzt_zeigen;
static void zeigen(void)
{
    int i;
    unsigned char *vga = (unsigned char *)(0xA0000 + __djgpp_conventional_base);
    uclock_t jetzt = uclock();
    if (jetzt - letzt_zeigen < (uclock_t)(UCLOCKS_PER_SEC / 72)) vsync();
    else while (inportb(0x3DA) & 1) ;          /* wenigstens nicht mitten in einer Zeile umschalten */
    letzt_zeigen = uclock();
    outportb(0x3C8, 0);
    if (pal_hell >= 64) for (i = 0; i < 768; i++) outportb(0x3C9, pal[i]);
    else for (i = 0; i < 768; i++) outportb(0x3C9, pal[i] * (pal_hell < 0 ? 0 : pal_hell) >> 6);
    memcpy(vga, fb, W * H);
}

static void put16(FILE *f, int v) { fputc(v & 255, f); fputc(v >> 8, f); }
static void put32(FILE *f, long v) { put16(f, v & 0xFFFF); put16(f, (v >> 16) & 0xFFFF); }
static void bmp_speichern(const char *name)
{
    FILE *f = fopen(name, "wb");
    int i, y;
    if (!f) return;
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

/* Musikstueck laden: 0 = MUSIK.RAW (Titel), 1..9 = MUSIK1.RAW.. (je Strecke und Stimmung).
   Fehlt eine Datei, laeuft einfach das Titelstueck weiter. */
static int musik_nr = -1;
static int musik_laden(int nr)
{
    char name[16];
    FILE *f;
    long len;
    signed char *neu, *alt_buf;
    if (nr) sprintf(name, "MUSIK%d.RAW", nr); else strcpy(name, "MUSIK.RAW");
    f = fopen(name, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
    disable(); alt_buf = musik; musik = NULL; enable();      /* Mischer spielt so lange Stille */
    free(alt_buf);
    neu = malloc(len);
    if (!neu || fread(neu, 1, len, f) != (size_t)len) { fclose(f); free(neu); musik_nr = -1; return 0; }
    fclose(f);
    disable(); musik_len = len; mpos = 0; musik = neu; enable();
    musik_nr = nr;
    return 1;
}
void musik_wahl(int nr)
{
    if (nr == musik_nr) return;
    if (!musik_laden(nr) && nr) musik_laden(0);
    musik_nr = nr;          /* nicht bei jedem Bild neu versuchen */
}

int main(int argc, char **argv)
{
    int i, nosound = 0, nojoy = 0, quit = 0, nbild = 0, nr = 0, start = -1;
    long dauer = 0, bilder[32], ticks = 0, frames = 0, logik = 0;
    FILE *logf = NULL;
    uclock_t uc0;
    Eingabe e;
    for (i = 1; i < argc; i++) {
        if (!stricmp(argv[i], "-nosound")) nosound = 1;
        else if (!stricmp(argv[i], "-nojoy")) nojoy = 1;
        else if (!stricmp(argv[i], "-auto")) spiel_auto = 1;
        else if (!stricmp(argv[i], "-dauer") && i + 1 < argc) dauer = atol(argv[++i]);
        else if (!stricmp(argv[i], "-bild") && i + 1 < argc && nbild < 32) bilder[nbild++] = atol(argv[++i]);
        else if (!stricmp(argv[i], "-start") && i + 1 < argc) start = atoi(argv[++i]);
        else if (!stricmp(argv[i], "-log")) logf = fopen("MERLE.LOG", "w");
        else if (!stricmp(argv[i], "-test") && i + 1 < argc) test_aus = atoi(argv[++i]);
    }
    printf("MERLES WINTERFLITZER - ein Spiel fuer die Dave Box\nLade Musik ...\n");
    if (!musik_laden(0)) printf("MUSIK.RAW fehlt - Spiel laeuft ohne Musik.\n");
    if (!nojoy) joy_start();
    spiel_init();
    if (start >= 0) spiel_debug_start(start);
    set_mode(0x13);
    zeigen();
    if (!nosound) sb_ok = sb_start();
    if (logf) fprintf(logf, "sb=%d joy=%d (%d,%d)\n", sb_ok, joy_ok, joy_mx, joy_my);
    kb_start();
    uc0 = uclock();
    while (!quit) {
        long soll = (long)((double)(uclock() - uc0) * TICKS / UCLOCKS_PER_SEC);
        if (soll - ticks > 6) ticks = soll - 6;        /* nach Haengern nicht ewig nachholen */
        while (ticks < soll && !quit) {
            eingabe_lesen(&e);
            if (!spiel_tick(&e)) quit = 1;
            ticks++; logik++;
            for (i = 0; i < nbild; i++)
                if (bilder[i] == logik) {
                    char n[24];
                    spiel_zeichnen();
                    sprintf(n, "BILD%02d.BMP", nr++);
                    bmp_speichern(n);
                }
            if (dauer && logik >= dauer) quit = 1;
            sound_pumpe();
        }
        sound_pumpe();
        spiel_zeichnen();
        zeigen();
        frames++;
        if (logf && frames % 140 == 0) { fprintf(logf, "logik=%ld tick=%ld bilder=%ld zustand=%d strecke=%d\n", logik, ticks, frames, spiel_zustand_nr, spiel_strecke_nr); fflush(logf); }
    }
    kb_stop();
    sb_stop();
    set_mode(3);
    if (logf) { fprintf(logf, "ende tick=%ld bilder=%ld\n", ticks, frames); fclose(logf); }
    printf("Tschuess, Merle! Bis zum naechsten Winterflitzen.\n");
    return 0;
}

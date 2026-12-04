#define GFX_KEEP_PRINTF
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "gfx.h"
#include "stubs_gfx.h"

PolicyFn t_policy = NULL; void *t_ctx = NULL;
long t_prompts = 0, t_prompt_cap = 40000; jmp_buf t_keluar; int t_keluar_aktif = 0, t_softlock = 0;
int t_ending = 0; Player t_akhir; int t_ada_akhir = 0; int t_battle_event[16];
static const Player *att = NULL;
static char baris[T_MAXOPT * 2 + 64][240]; static int nb = 0; static char sebagian[480]; static int cetak = 0;

void t_reset(void) { nb = 0; sebagian[0] = 0; t_prompts = 0; t_softlock = 0; t_ending = 0; t_ada_akhir = 0; memset(t_battle_event, 0, sizeof t_battle_event); att = NULL; }
void t_cetak(int hidup) { cetak = hidup; }

static void tambah_baris(const char *s) {
    if (nb == (int)(sizeof baris / sizeof baris[0])) { memmove(baris[0], baris[1], sizeof baris[0] * (size_t)(nb - 1)); nb--; }
    snprintf(baris[nb], 240, "%.239s", s); nb++;
}
int gx_printf(const char *fmt, ...) {
    char tmp[4096]; va_list ap; int n, i;
    va_start(ap, fmt); n = vsnprintf(tmp, sizeof tmp, fmt, ap); va_end(ap);
    if (cetak) fputs(tmp, stdout);
    for (i = 0; tmp[i]; i++) {
        if (tmp[i] == '\n') { tambah_baris(sebagian); sebagian[0] = 0; }
        else { size_t L = strlen(sebagian); if (L < sizeof sebagian - 1) { sebagian[L] = tmp[i]; sebagian[L + 1] = 0; } }
    }
    return n;
}
int gx_pilih(int min, int max) {
    MenuT m; int k, i, pick;
    if (sebagian[0]) { tambah_baris(sebagian); sebagian[0] = 0; }
    memset(&m, 0, sizeof m); m.n = max - min + 1; if (m.n > T_MAXOPT) m.n = T_MAXOPT;
    for (i = nb - 1; i >= 0; i--) {              /* ambil "k. teks" dari ujung log, seperti jembatan */
        char *end; long num = strtol(baris[i], &end, 10);
        if (end != baris[i] && end[0] == '.' && end[1] == ' ' && num >= min && num < min + m.n && !m.teks[num - min][0])
            strncpy(m.teks[num - min], end + 2, 239);
    }
    for (k = 0; k < m.n; k++) if (!m.teks[k][0]) snprintf(m.teks[k], 239, "Pilihan %d", min + k);
    nb = 0;
    if (++t_prompts > t_prompt_cap) { t_softlock = 1; if (t_keluar_aktif) longjmp(t_keluar, 1); return min; }
    pick = t_policy ? t_policy(&m, min, max, t_ctx) : min;
    if (pick < min || pick > max) pick = min;
    return pick;
}
void gx_lanjut(void) { nb = 0; }
void gx_bersih(void) { nb = 0; }

void gfx_attach(const Player *p) { att = p; }
void gfx_scene_set(int s) { (void)s; }
void gfx_push(int s) { (void)s; }
void gfx_pop(void) {}
void gfx_battle_begin(const char *n, int j, int t, int h) { (void)n; (void)j; (void)t; (void)h; t_battle_event[15]++; }
void gfx_battle_status(int k) { (void)k; }
void gfx_battle_end(void) {}
void gfx_event(int type, int a, int b) { (void)a; (void)b; if (type >= 0 && type < 15) t_battle_event[type]++; }
void gfx_ending(int e) { t_ending = e; if (att) { t_akhir = *att; t_ada_akhir = 1; } }

const Player *t_pemain(void) { return att; }
void gfx_journal_sync(const char *teks, int panjang) { (void)teks; (void)panjang; }

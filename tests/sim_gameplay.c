#define GFX_KEEP_PRINTF
/* Simulasi gameplay penuh (jalankanGame) dalam-proses: beberapa kebijakan bot, deteksi softlock, statistik keseimbangan. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "player.h"
#include "util.h"
#include "ending.h"
#include "story.h"
#include "aksi.h"
#include "game.h"
#include "stubs_gfx.h"

typedef struct { int kind, jalurTarget; unsigned long hubVisit; int lastShop; } Ctx;
enum { POL_ACAK, POL_CERITA, POL_JALUR };
static const char *NAMA_POL[] = { "ACAK", "CERITA", "JALUR" };

static int mulai_dengan(const char *s, const char *awal) { return strncmp(s, awal, strlen(awal)) == 0; }
static int cari(const MenuT *m, const char *awal) { int i; for (i = 0; i < m->n; i++) if (mulai_dengan(m->teks[i], awal)) return i; return -1; }
static int ada_teks(const MenuT *m, const char *sub) { int i; for (i = 0; i < m->n; i++) if (strstr(m->teks[i], sub)) return i; return -1; }

static int harga_opsi(const char *t) { const char *h = strrchr(t, '-'); return h ? atoi(h + 1) : 9999; }

static int jalur_label(const char *label) {   /* jalur baris registry dengan label ini (-1 bila tidak ada/umum) */
    int i, n = aksiTotal();
    for (i = 0; i < n; i++) { const AksiCerita *a = storyAksiKe(i); if (a && strcmp(a->label, label) == 0) return a->jalur; }
    return -1;
}

static int policy(const MenuT *m, int min, int max, void *vc) {
    Ctx *c = (Ctx *)vc; const Player *p = t_pemain(); int i, k;
    if (getenv("DBG") && t_prompts > t_prompt_cap - 6) { printf("-- menu (umur %d, E%d, emas %d, HP %d):", p ? p->umur : -1, p ? p->energi : -1, p ? p->stat[STAT_KEKAYAAN] : -1, p ? p->stat[STAT_KESEHATAN] : -1); for (i = 0; i < m->n; i++) printf(" | %d:%.40s", min + i, m->teks[i]); printf("\n"); }
    if (c->kind == POL_ACAK) return min + (int)(rand() % (max - min + 1));      /* memakai rand() uji; wajar: tidak ada tuntutan paritas di sini */
    if (!p) return min;
    if (m->n == 5 && mulai_dengan(m->teks[0], "Serang")) {                    /* menu combat */
        if (p->stat[STAT_KESEHATAN] < 40 && p->ramuan[RAMUAN_HEAL] > 0) return min + 2;
        return min;
    }
    if (m->n >= 2 && mulai_dengan(m->teks[m->n - 1], "Batal") && ada_teks(m, "Ramuan") >= 0) {   /* menu ramuan */
        i = cari(m, "Ramuan Penyembuh"); if (i >= 0 && p->stat[STAT_KESEHATAN] < 70) return min + i;
        i = cari(m, "Ramuan Kekuatan"); if (i >= 0) return min + i;
        i = cari(m, "Ramuan Penyegar"); if (i >= 0 && p->energi == 0) return min + i;
        return max;
    }
    if ((k = cari(m, "Akhiri hari")) >= 0) {                                    /* menu hari aksi */
        int ix = ada_teks(m, "Menjalani kisah"), gold = p->stat[STAT_KEKAYAAN];
        if (p->stat[STAT_KESEHATAN] < 60 && p->ramuan[RAMUAN_HEAL] > 0) { i = cari(m, "Pakai Ramuan"); if (i >= 0) return min + i; }
        /* ekonomi: kunjungi pandai besi/toko bila mampu (sekali per kondisi energi agar tak berputar) */
        if (gold >= 18 && (p->levelEq[EQ_PEDANG] < 3 || p->levelEq[EQ_ZIRAH] < 3) && c->lastShop != p->umur * 16 + p->energi) {
            c->lastShop = p->umur * 16 + p->energi;
            i = (p->bahan[EQ_PEDANG] >= 3 || p->bahan[EQ_ZIRAH] >= 3 || p->levelEq[EQ_PEDANG] >= 0) ? cari(m, "Pandai Besi") : cari(m, "Toko");
            if (i >= 0) return min + i;
        }
        if (ix >= 0 && p->energi >= 1 && rand() % 100 < 70) { c->hubVisit++; return min + ix; }
        if (p->energi >= 1) {                                                   /* aktivitas inti yang terjangkau, acak */
            int pilih[16], np = 0;
            for (i = 0; i < m->n && np < 16; i++) if (strstr(m->teks[i], "[Energi -")) { int e = atoi(strstr(m->teks[i], "[Energi -") + 9); if (e <= p->energi) pilih[np++] = i; }
            if (np) return min + pilih[rand() % np];
        }
        return min + k;
    }
    if (cari(m, "Ramuan Penyembuh") >= 0 && ada_teks(m, "Keluar") >= 0) {      /* toko */
        int gold = p->stat[STAT_KEKAYAAN];
        static const char *bahanNama[3] = { "Bijih Besi", "Kulit Keras", "Batu Permata" };
        for (i = 0; i < 2; i++)
            if (p->levelEq[i] < 0 && p->bahan[i] < 3 && (k = cari(m, bahanNama[i])) >= 0 && gold > harga_opsi(m->teks[k])) return min + k;
        if (p->ramuan[RAMUAN_HEAL] < 4 && (k = cari(m, "Ramuan Penyembuh")) >= 0 && gold > harga_opsi(m->teks[k]) + 3) return min + k;
        return min + ada_teks(m, "Keluar");
    }
    if (ada_teks(m, "Rakit") >= 0 || ada_teks(m, "Tingkatkan") >= 0) {         /* pandai besi: beli yang mampu, utamakan pedang lalu zirah */
        int gold = p->stat[STAT_KEKAYAAN];
        for (i = 0; i < m->n; i++) {
            int harga = harga_opsi(m->teks[i]);
            if ((strstr(m->teks[i], "Rakit") || strstr(m->teks[i], "Tingkatkan")) && !strstr(m->teks[i], "Amulet") && harga < gold) {
                const char *bu = strstr(m->teks[i], "butuh "), *pu = strstr(m->teks[i], "punya ");
                if (strstr(m->teks[i], "Rakit") && bu && pu && atoi(pu + 6) < atoi(bu + 6)) continue;   /* bahan belum cukup */
                if (strstr(m->teks[i], "Tingkatkan") && (bu = strstr(m->teks[i], "butuh ")) && (pu = strstr(m->teks[i], "punya ")) && atoi(pu + 6) < atoi(bu + 6)) continue;
                return min + i;
            }
        }
        return min + ada_teks(m, "Keluar");
    }
    if (ada_teks(m, "kembali ke jalan semula") >= 0 || (m->n && strstr(m->teks[m->n - 1], "kembali ke jalan semula"))) {   /* hub/simpul cerita */
        int best = -1, bj = -1;
        if (c->kind == POL_JALUR) {
            for (i = 0; i < m->n - 1; i++) { int j = jalur_label(m->teks[i]); if (j == c->jalurTarget) { best = i; break; } if (j >= 0 && bj < 0) bj = i; }
            if (best >= 0) return min + best;
        }
        return min + (int)(rand() % (m->n > 1 ? m->n - 1 : 1));                 /* acak, tidak pernah "kembali" */
    }
    if (m->n >= 2 && mulai_dengan(m->teks[m->n - 1], "Batal")) return max;
    if (ada_teks(m, "Keluar") >= 0) return min + ada_teks(m, "Keluar");
    return min;
}

typedef struct {
    int n, softlock, selesai106, gagal[3], menang_umum[3];
    int jalur_end[JUMLAH_JALUR]; long prompts, maxPrompts, jmlJurnal, maxJurnal, penuh, hub;
    long tier_total, flag_total, maxPoin, boss[4], statSalah; long umurTotal;
} Metrik;

static void periksa_akhir(Metrik *M) {
    int i;
    if (!t_ada_akhir) return;
    for (i = 0; i < JUMLAH_STAT; i++) if (t_akhir.stat[i] < STAT_MIN || t_akhir.stat[i] > STAT_MAX) M->statSalah++;
    for (i = 0; i < JUMLAH_RAMUAN; i++) if (t_akhir.ramuan[i] < 0 || t_akhir.ramuan[i] > RAMUAN_MAKS) M->statSalah++;
    for (i = 0; i < JUMLAH_EQ; i++) if (t_akhir.bahan[i] < 0 || t_akhir.bahan[i] > BAHAN_MAKS || t_akhir.levelEq[i] > EQ_LEVEL_MAKS) M->statSalah++;
    for (i = 0; i < JUMLAH_JALUR; i++) if (t_akhir.jalur[i] < 0 || t_akhir.jalur[i] > JALUR_MAKS) M->statSalah++;
    if (t_akhir.energi < 0 || t_akhir.energi > t_akhir.energiMaks) M->statSalah++;
    if (t_akhir.karma < KARMA_MIN || t_akhir.karma > KARMA_MAX) M->statSalah++;
    for (i = FLG_JUMLAH; i < JUMLAH_FLAG; i++) if (punyaFlag(&t_akhir, i)) M->statSalah++;        /* flag di luar yang terdaftar tak boleh muncul */
}

int main(int argc, char **argv) {
    int N = argc > 1 ? atoi(argv[1]) : 100, pol, i; volatile int g;
    unsigned char kena[MAXAKSI], kenaAll[MAXAKSI]; static int total = 0, covered = 0, softlock_total = 0, galat_total = 0;
    memset(kenaAll, 0, sizeof kenaAll);
    printf("=== SIMULASI GAMEPLAY (%d game per kebijakan; versi dengan V5.3 + Duskit) ===\n", N);
    for (pol = 0; pol < 8; pol++) {
        Ctx c = { pol == 0 ? POL_ACAK : (pol == 1 ? POL_CERITA : POL_JALUR), pol >= 2 ? pol - 2 : 0, 0, -1 };
        Metrik M; memset(&M, 0, sizeof M); t_policy = policy; t_ctx = &c;
        if (pol >= 2) { /* JALUR[0..5] */ }
        for (g = 0; g < N; g++) {
            M.n++; srand(10000u + (unsigned)g * 7919u + (unsigned)pol * 31u); t_reset(); t_prompt_cap = getenv("CAP") ? atol(getenv("CAP")) : 60000; t_keluar_aktif = 1;
            if (setjmp(t_keluar)) { M.softlock++; continue; }
            jalankanGame();
            M.prompts += t_prompts; if (t_prompts > M.maxPrompts) M.maxPrompts = t_prompts;
            if (t_ending >= ENDING_GAGAL_KESEHATAN && t_ending <= ENDING_GAGAL_MISKIN) M.gagal[t_ending - 1]++;
            else if (t_ending >= ENDING_MANDIRI && t_ending <= ENDING_BERTAHAN) M.menang_umum[t_ending - ENDING_MANDIRI]++;
            else if (t_ending >= ENDING_JALUR_AWAL && t_ending < ENDING_JUMLAH) M.jalur_end[t_ending - ENDING_JALUR_AWAL]++;
            if (t_ending >= ENDING_MANDIRI) M.selesai106++;
            if (t_ada_akhir) {
                int tt = 0, fl = 0, mx = 0;
                M.umurTotal += t_akhir.umur;
                for (i = 0; i < JUMLAH_JALUR; i++) { tt += jalurTier(&t_akhir, i); if (t_akhir.jalur[i] > mx) mx = t_akhir.jalur[i]; }
                for (i = 0; i < FLG_JUMLAH; i++) fl += punyaFlag(&t_akhir, i);
                M.tier_total += tt; M.flag_total += fl; if (mx > M.maxPoin) M.maxPoin = mx;
                for (i = 0; i < 3; i++) M.boss[i] += punyaFlag(&t_akhir, FLG_BOS1 + i);
                M.boss[3] += punyaFlag(&t_akhir, FLG_BOS4);
            }
            M.jmlJurnal += jr.panjang; if (jr.panjang > M.maxJurnal) M.maxJurnal = jr.panjang; M.penuh += jr.penuh;
#ifndef NO_V53
            if (jr.teks == NULL || (int)strlen(jr.teks) != jr.panjang) galat_total++;   /* jurnal selalu konsisten */
#endif
            periksa_akhir(&M);
        }
        t_keluar_aktif = 0; M.hub = (long)c.hubVisit; softlock_total += M.softlock;
        printf("\n[kebijakan %s%s%d] n=%d\n", NAMA_POL[c.kind], c.kind == POL_JALUR ? " jalur=" : "", c.kind == POL_JALUR ? c.jalurTarget : 0, M.n - M.softlock);
        printf("  tamat (umur>=106): %d/%d  | gagal: kesehatan %d, mental %d, miskin %d\n", M.selesai106, M.n, M.gagal[0], M.gagal[1], M.gagal[2]);
        printf("  ending umum: mandiri %d, komunitas %d, bertahan %d | ending jalur:", M.menang_umum[0], M.menang_umum[1], M.menang_umum[2]);
        for (i = 0; i < JUMLAH_JALUR; i++) printf(" %d", M.jalur_end[i]);
        printf("\n  boss dikalahkan (Alfa/Kepala/Naga/Duskit): %ld/%ld/%ld/%ld | umur rata2 %.1f\n", M.boss[0], M.boss[1], M.boss[2], M.boss[3], M.n ? (double)M.umurTotal / M.n : 0.0);
        printf("  prompt rata2 %.0f, maks %ld | kunjungan hub %ld | tingkat jalur rata2 %.2f | flag rata2 %.1f | poin jalur maks %ld\n",
               M.n ? (double)M.prompts / M.n : 0.0, M.maxPrompts, M.hub, M.n ? (double)M.tier_total / M.n : 0.0, M.n ? (double)M.flag_total / M.n : 0.0, M.maxPoin);
        printf("  jurnal rata2 %ld B, maks %ld B, penuh %ld | pelanggaran batas stat/inventory %ld | SOFTLOCK %d\n", M.n ? M.jmlJurnal / M.n : 0, M.maxJurnal, M.penuh, M.statSalah, M.softlock);
        galat_total += (int)M.statSalah;
        total = storyCakupan(kena, MAXAKSI); for (i = 0; i < total; i++) kenaAll[i] |= kena[i];
    }
    for (i = 0; i < total; i++) covered += kenaAll[i];
    printf("\nCAKUPAN registry: %d/%d aksi pernah dijalankan (%.0f%%)\n", covered, total, total ? 100.0 * covered / total : 0.0);
    printf("RINGKASAN: softlock=%d, pelanggaran invarian=%d\n", softlock_total, galat_total);
    return (softlock_total || galat_total) ? 1 : 0;
}

/* Uji tanpa layar: bot memainkan ribuan kehidupan lewat API game.h.
 * Pakai: sim [jumlah] [strategi] [offset-seed]
 *   strategi: acak | hati | belanja | fuzz | angka 0..5 (hati-hati yang memburu jalur itu)
 * Dikompilasi dengan -DV53 untuk memakai statistik V5.3 (penyebab kematian, combat, ramuan);
 * tanpa -DV53 sim ini juga jalan di sumber V5.2 sebagai pembanding. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

enum { S_ACAK, S_HATI, S_BELANJA, S_FUZZ };
static int strategi = S_HATI, target = -1, rutinBelanja;

static int cari(const char *s) {
    int i;
    for (i = 0; i < nopt; i++) if (strstr(opts[i].label, s)) return i;
    return -1;
}

static int pilihHati(void) {
    int i, k = -1, k2 = -1;
    if (target >= 0)
        for (i = 0; i < nopt; i++)
            if (opts[i].kind == 0 /* KD_AKSI */) {
                int n = aksiTotal(), j;
                for (j = 0; j < n; j++) {
                    const Aksi *a = aksiKe(j);
                    if (a->label == NULL) continue;
                    if (a->jalur == target && strcmp(a->label, opts[i].label) == 0) return i;
                }
            }
    for (i = 0; i < nopt; i++) {
        /* hanya buka tas bila benar-benar punya ramuan penyembuh (V5.3 menolak ramuan tanpa efek) */
        if (pl.stat[STAT_KESEHATAN] < 40 && pl.ramuan[RAMUAN_HEAL] > 0 &&
            (strstr(opts[i].label, "membuka tas") || strstr(opts[i].label, "meraih ramuan"))) return i;
        if (strstr(opts[i].label, "Aku menyerang")) k = i;
        if (pl.stat[STAT_KESEHATAN] <= 75 && strstr(opts[i].label, "ramuan penyembuh (x")) return i;
        if (strstr(opts[i].label, "mengurungkan niat")) k2 = i;   /* tas terbuka tapi tak perlu minum */
    }
    if (k2 >= 0) return k2;
    if (k >= 0 && rand() % 4) return k;
    return rand() % nopt;
}

/* Bot belanja: mengisi ramuan penyembuh, merakit lalu meningkatkan perlengkapan, lalu bertindak hati-hati. */
static int pilihBelanja(void) {
    int i, emas = pl.stat[STAT_KEKAYAAN];
    int dalamToko = cari("selesai berbelanja") >= 0, dalamBengkel = cari("meninggalkan bengkel") >= 0, dalamPasar = cari("pergi meninggalkan pasar") >= 0;
    if (dalamToko || dalamBengkel || dalamPasar) {
        if (++rutinBelanja > 8) {                          /* cegah putaran tanpa hasil */
            rutinBelanja = 100;                            /* tetap > 8: semua scene belanja memilih keluar sampai kembali ke hub */
            if (dalamToko) return cari("selesai berbelanja");
            if (dalamBengkel) return cari("meninggalkan bengkel");
            return cari("pergi meninggalkan pasar");
        }
        if (dalamToko) {
            if (emas >= 20 && pl.ramuan[RAMUAN_HEAL] < 3 && (i = cari("membeli ramuan penyembuh")) >= 0) return i;
            for (i = 0; i < JUMLAH_EQ; i++)
                if (pl.levelEq[i] < 0 && pl.bahan[i] < 3 && emas >= 15) { int k = cari(i == 0 ? "membeli bijih besi" : i == 1 ? "membeli kulit keras" : "membeli batu permata"); if (k >= 0) return k; }
            return cari("selesai berbelanja");
        }
        if (dalamBengkel) {
            for (i = 0; i < JUMLAH_EQ; i++)
                if ((pl.levelEq[i] < 0 && pl.bahan[i] >= 3 && emas > 12) || (pl.levelEq[i] >= 0 && pl.levelEq[i] < 3 && emas > 20 + 15 * pl.levelEq[i])) {
                    int k = cari(pl.levelEq[i] < 0 ? "merakit" : "meningkatkan");
                    if (k >= 0) return k;
                }
            return cari("meninggalkan bengkel");
        }
        if (emas >= 15 && rutinBelanja <= 2) { i = cari("masuk ke toko"); if (i >= 0) return i; }
        if (rutinBelanja <= 4) { i = cari("mampir ke bengkel"); if (i >= 0) return i; }
        return cari("pergi meninggalkan pasar");
    }
    rutinBelanja = 0;
    if (emas >= 18 && (i = cari("mampir ke pasar")) >= 0 && rand() % 3 == 0) return i;
    return pilihHati();
}

static int pilihBot(void) {
    int k = -1;
    switch (strategi) {
    case S_ACAK: return rand() % nopt;
    case S_BELANJA: k = pilihBelanja(); break;
    default: k = pilihHati(); break;
    }
    return (k >= 0 && k < nopt) ? k : rand() % nopt;
}

int main(int argc, char **argv) {
    int runs = argc > 1 ? atoi(argv[1]) : 1000;
    unsigned offs = argc > 3 ? (unsigned)atoi(argv[3]) : 0;
    int r, cnt[ENDING_JUMLAH] = {0}, maxLen = 0, stuck = 0, maxSteps = 0, flagsSeen[FLG_JUMLAH] = {0}, f, penuh = 0, invalid = 0;
    long totLen = 0, totSteps = 0, totUmur = 0, totStat[JUMLAH_STAT] = {0};
    long sebab[8] = {0}; long mB = 0, mBoss = 0, dB = 0, dBoss2 = 0, cMenang = 0, cKabur = 0, cDamai = 0, cMulai = 0, pulih = 0, rDipakai = 0, rTolak = 0, dMusuh = 0, dBoss = 0;
    if (argc > 2) {
        if (!strcmp(argv[2], "acak")) strategi = S_ACAK;
        else if (!strcmp(argv[2], "belanja")) strategi = S_BELANJA;
        else if (!strcmp(argv[2], "fuzz")) strategi = S_FUZZ;
        else if (!strcmp(argv[2], "hati")) strategi = S_HATI;
        else if (argv[2][0] >= '0' && argv[2][0] <= '5' && !argv[2][1]) { target = argv[2][0] - '0'; strategi = S_HATI; }
        else if (!strcmp(argv[2], "-1")) strategi = S_HATI;
        else { fprintf(stderr, "strategi tidak dikenal: %s\n", argv[2]); return 2; }
    }
    if (runs < 1) runs = 1;
    for (r = 0; r < runs; r++) {
        int steps = 0;
        gameMulai(1000u + offs + (unsigned)r);
        gameAwal();
        rutinBelanja = 0;
        while (!gameSelesai() && steps < 20000) {
            if (nopt <= 0) { if (stuck < 3) printf("run %d: opsi kosong!\n", r); stuck++; break; }
            if (strategi == S_FUZZ) gamePilih(rand() % (nopt + 12) - 6);   /* termasuk indeks tak valid */
            else gamePilih(pilihBot());
            steps++;
            for (f = 0; f < FLG_JUMLAH; f++) if (punyaFlag(&pl, f)) flagsSeen[f] = 1;
        }
        if (!gameSelesai()) { if (stuck < 3) { int q; printf("run %d: tidak selesai (umur %d, hari %d)\n", r, pl.umur, hari);
              if (stuck == 0) for (q = 0; q < nopt && q < 12; q++) printf("   opsi %d: %.70s\n", q, opts[q].label); }
            stuck++; }
        else {
            cnt[hasil]++;
            totUmur += pl.umur;
            for (f = 0; f < JUMLAH_STAT; f++) totStat[f] += pl.stat[f];
#ifdef V53
            if (gameSebabKode() >= 0 && gameSebabKode() < 8) sebab[gameSebabKode()]++;
#endif
        }
#ifdef V53
        { const GameStat *g = gameStatistik();
          cMulai += g->combatMulai; cMenang += g->combatMenang; cKabur += g->combatKabur; cDamai += g->combatDamai;
          pulih += g->pulihHP; rDipakai += g->ramuanDipakai; rTolak += g->ramuanDitolak; dMusuh += g->dmgMusuh; dBoss += g->dmgBoss;
          invalid += g->aksiInvalid; mB += g->menangBiasa; mBoss += g->menangBoss; dB += g->dmgMenangBiasa; dBoss2 += g->dmgMenangBoss; }
        if (jr.penuh) penuh++;
#endif
        if (jr.panjang > maxLen) maxLen = jr.panjang;
        totLen += jr.panjang; totSteps += steps;
        if (steps > maxSteps) maxSteps = steps;
    }
    printf("runs %d  macet %d  langkah rata2 %ld maks %d  buku rata2 %ld maks %d\n",
           runs, stuck, totSteps / runs, maxSteps, totLen / runs, maxLen);
    for (r = 1; r < ENDING_JUMLAH; r++) printf("ending %-2d %-30s %d\n", r, namaEnding((Ending)r), cnt[r]);
    { int sel = runs - stuck; if (sel < 1) sel = 1;
      printf("umur akhir rata2 %.1f | stat akhir rata2: Kes %.1f Men %.1f Emas %.1f Rep %.1f\n", (double)totUmur / sel,
             (double)totStat[0] / sel, (double)totStat[1] / sel, (double)totStat[2] / sel, (double)totStat[3] / sel); }
#ifdef V53
    printf("penyebab gagal: musuh %ld, boss %ld, aksi/kejadian %ld, kemiskinan %ld, tekanan batin %ld\n",
           sebab[SEBAB_MUSUH], sebab[SEBAB_BOSS], sebab[SEBAB_AKSI], sebab[SEBAB_BIAYA], sebab[SEBAB_MENTAL]);
    printf("combat: mulai %ld, menang %ld, kabur %ld, damai %ld | dmg musuh %ld, dmg boss %ld | pemulihan pasca-combat HP %ld\n",
           cMulai, cMenang, cKabur, cDamai, dMusuh, dBoss, pulih);
    printf("damage rata2 per combat MENANG: biasa %.1f (n=%ld) boss %.1f (n=%ld)\n", mB ? (double)dB / (double)mB : 0.0, mB, mBoss ? (double)dBoss2 / (double)mBoss : 0.0, mBoss);
    printf("ramuan: dipakai %ld, ditolak (tanpa efek) %ld | buku penuh %d | langkah tak valid ditolak %d\n", rDipakai, rTolak, penuh, invalid);
#else
    (void)penuh; (void)invalid; (void)sebab; (void)cMenang; (void)cKabur; (void)cDamai; (void)cMulai; (void)pulih;
    (void)rDipakai; (void)mB; (void)mBoss; (void)dB; (void)dBoss2; (void)rTolak; (void)dMusuh; (void)dBoss;
#endif
    printf("flag (pernah dimiliki): ");
    for (f = 0; f < FLG_JUMLAH; f++) printf("%d:%d ", f, flagsSeen[f]);
    printf("\n");
#ifdef V53
    gameBersihkan();
#endif
    return stuck != 0;
}

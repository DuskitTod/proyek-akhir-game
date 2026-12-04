#define GFX_KEEP_PRINTF
/* Uji unit modul hasil integrasi Kisah + V5.3. Dikompilasi dengan -DGFX dan stub (tanpa thread/raylib). */
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <stdlib.h>
#include "player.h"
#include "util.h"
#include "item.h"
#include "journal.h"
#include "validasi.h"
#include "ending.h"
#include "story.h"
#include "aksi.h"
#include "outcome.h"
#include "stubs_gfx.h"

static int lulus = 0, gagal = 0;
#define CHECK(c) do { if (c) lulus++; else { gagal++; printf("  GAGAL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define GRUP(n) printf("[%s]\n", n)

static int policy_pertama(const MenuT *m, int min, int max, void *c) { (void)m; (void)c; (void)max; return min; }

static void u_util(void) {
    int v = -1;
    GRUP("util");
    CHECK(parseAngka("12", 1, 20, &v) == PARSE_OK && v == 12);
    CHECK(parseAngka("  7  ", 1, 20, &v) == PARSE_OK && v == 7);
    CHECK(parseAngka("", 1, 20, &v) == PARSE_KOSONG);
    CHECK(parseAngka("   ", 1, 20, &v) == PARSE_KOSONG);
    CHECK(parseAngka(NULL, 1, 20, &v) == PARSE_NULL);
    CHECK(parseAngka("abc", 1, 20, &v) == PARSE_BUKAN_ANGKA);
    CHECK(parseAngka("12abc", 1, 20, &v) == PARSE_BUKAN_ANGKA);
    CHECK(parseAngka("0", 1, 20, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK(parseAngka("99999999999999999999", 1, 20, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK(parseAngka("-5", -10, 10, &v) == PARSE_OK && v == -5);
    CHECK(tambahJenuh(INT_MAX, 1) == INT_MAX && tambahJenuh(INT_MIN, -1) == INT_MIN && tambahJenuh(5, -7) == -2);
    CHECK(batasi(5, 0, 3) == 3 && batasi(-5, 0, 3) == 0 && batasi(2, 0, 3) == 2 && batasi(2, 3, 0) == 2);
    { char b[8]; CHECK(salinTeks(b, 8, "abcdefghijkl") == 7 && strcmp(b, "abcdefg") == 0); CHECK(salinTeks(b, 8, NULL) == 0 && b[0] == 0);
      strcpy(b, "abc"); CHECK(tambahTeks(b, 8, "defghij") == 7 && strcmp(b, "abcdefg") == 0); }
    srand(1); CHECK(acak(5, 5) == 5); CHECK(acak(9, 3) == 9);
    { int i, ok = 1; srand(2); for (i = 0; i < 1000; i++) { int r = acak(-3, 3); if (r < -3 || r > 3) ok = 0; } CHECK(ok); }
    CHECK(peluang(0) == 0 && peluang(100) == 1 && peluang(-4) == 0 && peluang(400) == 1);
}

static void u_player(void) {
    Player p; int i;
    GRUP("player & jalur & flag");
    inisialisasiPlayer(&p);
    CHECK(p.stat[STAT_KESEHATAN] == 70 && p.stat[STAT_MENTAL] == 60 && p.stat[STAT_KEKAYAAN] == 30 && p.stat[STAT_REPUTASI] == 20);  /* baseline Kisah */
    CHECK(p.energi == ENERGI_AWAL && p.levelEq[EQ_PEDANG] == -1);
    for (i = 0; i < JUMLAH_JALUR; i++) CHECK(p.jalur[i] == 0);
    for (i = 0; i < JUMLAH_FLAG; i++) CHECK(!punyaFlag(&p, i));
    setFlag(&p, FLG_BOS4); CHECK(punyaFlag(&p, FLG_BOS4) && !punyaFlag(&p, FLG_BOS3)); clearFlag(&p, FLG_BOS4); CHECK(!punyaFlag(&p, FLG_BOS4));
    setFlag(&p, -1); setFlag(&p, JUMLAH_FLAG); setFlag(NULL, 3); CHECK(!punyaFlag(&p, -1) && !punyaFlag(&p, JUMLAH_FLAG) && !punyaFlag(NULL, 0));
    CHECK(FLG_JUMLAH <= JUMLAH_FLAG && FLG_BOS4 > FLG_BOS3);
    tambahJalur(&p, JALUR_PEDANG, 50); tambahJalur(&p, JALUR_PEDANG, 200); CHECK(jalurPoin(&p, JALUR_PEDANG) == JALUR_MAKS);
    tambahJalur(&p, JALUR_PEDANG, -500); CHECK(jalurPoin(&p, JALUR_PEDANG) == 0);
    tambahJalur(&p, 99, 5); tambahJalur(&p, -1, 5); CHECK(jalurPoin(&p, 99) == 0);
    CHECK(jalurTier(&p, JALUR_AKAR) == 0); setFlag(&p, FLG_AKAR1); setFlag(&p, FLG_AKAR2); CHECK(jalurTier(&p, JALUR_AKAR) == 2 && jalurTier(&p, JALUR_PEDANG) == 0);
    ubahStat(&p, STAT_KESEHATAN, INT_MAX); CHECK(p.stat[STAT_KESEHATAN] == STAT_MAX);
    ubahStat(&p, STAT_KESEHATAN, INT_MIN); CHECK(p.stat[STAT_KESEHATAN] == STAT_MIN);
    ubahStat(&p, 99, 5); ubahStat(&p, -1, 5); ubahKarma(&p, INT_MAX); CHECK(p.karma == KARMA_MAX); ubahKarma(&p, INT_MIN); CHECK(p.karma == KARMA_MIN);
    CHECK(tambahRamuan(&p, RAMUAN_HEAL, 120) == RAMUAN_MAKS && p.ramuan[RAMUAN_HEAL] == RAMUAN_MAKS);
    CHECK(tambahRamuan(&p, RAMUAN_HEAL, 1) == 0 && tambahRamuan(&p, 77, 1) == 0 && tambahRamuan(&p, RAMUAN_DMG, -3) == 0);
    p.bahan[0] = BAHAN_MAKS - 1; CHECK(tambahBahan(&p, 0, 5) == 1 && p.bahan[0] == BAHAN_MAKS);
    p.levelEq[EQ_PEDANG] = 99; CHECK(efekEq(&p, EQ_PEDANG) > 0 && efekEq(&p, 77) == 0);
    CHECK(JUMLAH_RAMUAN == 5);
}

static void u_item(void) {
    Player p; int efek = 0;
    GRUP("item (validasi pemakaian)");
    inisialisasiPlayer(&p); p.ramuan[RAMUAN_HEAL] = 3; p.stat[STAT_KESEHATAN] = STAT_MAX;
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 0, 0, &efek) == PAKAI_PENUH && p.ramuan[RAMUAN_HEAL] == 3);      /* tidak terbuang */
    p.stat[STAT_KESEHATAN] = 50;
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 0, 0, &efek) == PAKAI_OK && efek == 20 && p.stat[STAT_KESEHATAN] == 70 && p.ramuan[RAMUAN_HEAL] == 2);
    p.stat[STAT_KESEHATAN] = 95;
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 2, 0, &efek) == PAKAI_OK && p.stat[STAT_KESEHATAN] == STAT_MAX && efek == 5);   /* pulih dijepit max, efek = nyata */
    p.stat[STAT_KESEHATAN] = 10; p.ramuan[RAMUAN_HEAL] = 1;
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 3, 0, &efek) == PAKAI_OK && efek == 35 && p.ramuan[RAMUAN_HEAL] == 0);        /* Akar tingkat 3: 20+5*3 */
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 0, 0, NULL) == PAKAI_KEHABISAN);
    p.ramuan[RAMUAN_DMG] = 2;
    CHECK(itemPakai(&p, RAMUAN_DMG, 0, 0, 0, &efek) == PAKAI_KONTEKS && p.ramuan[RAMUAN_DMG] == 2);
    CHECK(itemPakai(&p, RAMUAN_DMG, 1, 0, 0, &efek) == PAKAI_OK && p.buffDmg && p.ramuan[RAMUAN_DMG] == 1);
    CHECK(itemPakai(&p, RAMUAN_DMG, 1, 0, 0, &efek) == PAKAI_SUDAH_AKTIF && p.ramuan[RAMUAN_DMG] == 1);
    p.ramuan[RAMUAN_KARMA] = 1; CHECK(itemPakai(&p, RAMUAN_KARMA, 0, 0, 0, &efek) == PAKAI_OK && p.buffKarma == RAMUAN_KARMA_BUFF);
    p.ramuan[RAMUAN_SEGAR] = 2; p.energiMaks = 5; p.energi = 5;
    CHECK(itemPakai(&p, RAMUAN_SEGAR, 0, 0, 0, &efek) == PAKAI_PENUH && p.ramuan[RAMUAN_SEGAR] == 2);
    p.energi = 4; CHECK(itemPakai(&p, RAMUAN_SEGAR, 0, 0, 0, &efek) == PAKAI_OK && p.energi == 5 && efek == 1);        /* energi tak melebihi maksimum */
    p.ramuan[RAMUAN_TENANG] = 1; p.stat[STAT_MENTAL] = STAT_MAX;
    CHECK(itemPakai(&p, RAMUAN_TENANG, 0, 0, 0, &efek) == PAKAI_PENUH && p.ramuan[RAMUAN_TENANG] == 1);
    p.stat[STAT_MENTAL] = 40; CHECK(itemPakai(&p, RAMUAN_TENANG, 0, 0, 0, &efek) == PAKAI_OK && p.stat[STAT_MENTAL] > 40);
    p.ramuan[RAMUAN_HEAL] = 4; p.stat[STAT_KESEHATAN] = 20;
    CHECK(itemPakai(&p, RAMUAN_HEAL, 0, 0, 1, &efek) == PAKAI_GAME_OVER && p.ramuan[RAMUAN_HEAL] == 4);
    CHECK(itemPakai(NULL, 0, 0, 0, 0, NULL) == PAKAI_TIDAK_VALID && itemPakai(&p, 42, 0, 0, 0, NULL) == PAKAI_TIDAK_VALID);
    CHECK(pesanPakai(PAKAI_PENUH, RAMUAN_HEAL)[0] != 0);
}

static void u_journal(void) {
    Journal j; int i;
    GRUP("journal");
    memset(&j, 0, sizeof j); jurnalReset(&j);
    CHECK(j.teks != NULL && j.panjang == 0 && j.teks[0] == 0);
    jurnalTulis(&j, "Halo %d", 1); jurnalSambung(&j, " dunia"); CHECK(strstr(j.teks, "Halo 1 dunia") != NULL);
    jurnalAturBatas(&j, 300); jurnalReset(&j);
    for (i = 0; i < 100; i++) jurnalTulis(&j, "Paragraf nomor %d yang cukup panjang untuk mengisi buffer.", i);
    CHECK(j.penuh == 1 && j.ditolak > 0 && j.terpotong > 0);                 /* penolakan tercatat, bukan hilang diam-diam */
    CHECK(j.panjang <= 300 && (int)strlen(j.teks) == j.panjang);           /* tidak pernah melewati batas */
    { int nolong = 1; const char *q = j.teks; while ((q = strstr(q, "Paragraf nomor")) != NULL) { if (!strstr(q, "buffer.")) nolong = 0; q++; } CHECK(nolong); }  /* tak ada kalimat terpotong */
    jurnalModePenting(&j, 1); jurnalTulis(&j, "========== TAMAT =========="); CHECK(strstr(j.teks, "TAMAT") != NULL);   /* ending selalu tertulis */
    jurnalBebas(&j); CHECK(j.teks == NULL);
    jurnalReset(&j); jurnalTulis(&j, "%s", "x"); jurnalBebas(&j);
    jurnalBebas(&j);                                                          /* aman dipanggil dua kali */
}

static void u_validasi(void) {
    char lap[8192]; int w = 0, galat;
    GRUP("validasi registry (pohon aksi V5.3 pada Kisah)");
    CHECK(aksiTotal() == 159);
    galat = validasiPohon(lap, sizeof lap, &w);
    if (galat) printf("%s\n", lap);
    CHECK(galat == 0);
    CHECK(validasiFlag(lap, sizeof lap) >= 0);
    CHECK(aksiCariId(-12345) == NULL && aksiKe(-1) == NULL && aksiKe(aksiTotal()) == NULL);
}

static void u_ending(void) {
    Player p; int j;
    GRUP("ending bertema jalur");
    inisialisasiPlayer(&p); p.umur = 106;
    CHECK(cekMenang(&p) != ENDING_NONE);
    for (j = 0; j < JUMLAH_JALUR; j++) {
        inisialisasiPlayer(&p); p.umur = 106; p.jalur[j] = JALUR_ENDING_MIN + 5;
        CHECK(cekMenang(&p) == (Ending)(ENDING_JALUR_AWAL + j));
        CHECK(namaEnding((Ending)(ENDING_JALUR_AWAL + j))[0] != 0 && (int)(ENDING_JALUR_AWAL + j) >= 4);
    }
    inisialisasiPlayer(&p); p.umur = 106; p.jalur[0] = JALUR_ENDING_MIN - 1; CHECK(cekMenang(&p) < ENDING_JALUR_AWAL);
    inisialisasiPlayer(&p); p.umur = 106; p.jalur[0] = JALUR_ENDING_MIN + 5; p.stat[STAT_MENTAL] = 20; CHECK(cekMenang(&p) < ENDING_JALUR_AWAL);   /* tubuh/pikiran harus terjaga */
    inisialisasiPlayer(&p); p.umur = 50; p.jalur[0] = 90; CHECK(cekMenang(&p) == ENDING_NONE);
    CHECK(ENDING_JUMLAH == ENDING_JALUR_AWAL + JUMLAH_JALUR && ENDING_JALUR_AWAL == 7);
    {   /* ending ASLI Kisah harus tetap terjangkau (tanpa jalur dominan) */
        int a, b, c, d, ada[ENDING_JUMLAH] = {0};
        for (a = 10; a <= 100; a += 15) for (b = 10; b <= 100; b += 15) for (c = 10; c <= 100; c += 15) for (d = 10; d <= 100; d += 15) {
            Ending e;
            inisialisasiPlayer(&p); p.umur = 106; p.stat[0] = a; p.stat[1] = b; p.stat[2] = c; p.stat[3] = d;
            e = cekMenang(&p); if (e > 0 && e < ENDING_JUMLAH) ada[e] = 1;
        }
        CHECK(ada[ENDING_MANDIRI] && ada[ENDING_KOMUNITAS] && ada[ENDING_BERTAHAN]);
    }
}

static void u_story(void) {
    Player p; int i, aksi = 0, e0;
    GRUP("story engine (adapter blocking)");
    t_policy = policy_pertama; t_reset();
    inisialisasiPlayer(&p); p.umur = 12; storyMulai(&p); storyCakupanReset();
    CHECK(jr.panjang > 0 && strstr(jr.teks, "tepi hutan") != NULL);
    for (i = 0; i < 20; i++) {                                                /* beberapa hari agar cuaca berganti */
        storyHariBaru(&p, 1, 1); resetEnergiHarian(&p);
        e0 = p.energi;
        if (storyHubTersedia(&p) && p.energi >= 1) { aksi += storyHub(&p); CHECK(p.energi <= e0); }
        CHECK(p.energi >= 0 && p.stat[STAT_KESEHATAN] >= 0 && p.stat[STAT_KESEHATAN] <= STAT_MAX);
        CHECK(p.stat[STAT_MENTAL] <= STAT_MAX && p.stat[STAT_REPUTASI] <= STAT_MAX && p.stat[STAT_KEKAYAAN] <= STAT_MAX);
        if (p.stat[STAT_KESEHATAN] <= 0) p.stat[STAT_KESEHATAN] = 50;         /* uji tidak sedang menguji kematian */
        if (p.stat[STAT_KEKAYAAN] <= 0) p.stat[STAT_KEKAYAAN] = 30;
        if (p.stat[STAT_MENTAL] <= 0) p.stat[STAT_MENTAL] = 30;
    }
    CHECK(aksi > 0);
    CHECK(jr.panjang > 200 && jr.teks[jr.panjang] == 0);
    CHECK(storyHarga(&p, 10) >= 1 && storyHarga(&p, 1) == 1);
    CHECK(storyNamaCuaca(-5)[0] != 0 && storyNamaCuaca(999)[0] != 0);
    setFlag(&p, FLG_KAWAN_PASAR); CHECK(storyHarga(&p, 10) == 10 - 1 - jalurTier(&p, JALUR_KANTONG));
    storyBossKalah(&p, 1); CHECK(punyaFlag(&p, FLG_BOS2)); storyBossKalah(&p, 3); CHECK(punyaFlag(&p, FLG_BOS4)); storyBossKalah(&p, 9);
    storyEnding(&p, ENDING_BERTAHAN); CHECK(strstr(jr.teks, "TAMAT") != NULL);
    storySelesai(); storySelesai();                                           /* aman dua kali */
}

int main(void) {
    printf("=== UJI UNIT INTEGRASI ===\n");
    u_util(); u_player(); u_item(); u_journal(); u_validasi(); u_ending(); u_story();
    printf("\nHASIL: %d lulus, %d gagal\n", lulus, gagal);
    return gagal ? 1 : 0;
}

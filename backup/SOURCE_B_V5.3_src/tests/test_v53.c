/* Uji otomatis V5.3 (white-box): menyertakan game.c agar fungsi static bisa diuji langsung.
 * Dijalankan dengan ASan + UBSan (lihat `make test`). Keluaran memisahkan PASS / FAIL / NOT TESTED. */
#include <limits.h>
#include "game.c"
#include "validasi.h"

static int nPass, nFail, nNot;
#define CHECK(nama, cond) do { if (cond) { nPass++; printf("PASS  %s\n", nama); } \
    else { nFail++; printf("FAIL  %s   (tests/test_v53.c:%d)\n", nama, __LINE__); } } while (0)
#define NOT_TESTED(nama, alasan) do { nNot++; printf("NOT TESTED  %s -- %s\n", nama, alasan); } while (0)
static void bagian(const char *t) { printf("\n--- %s ---\n", t); }

static int idxId(int id) { int i; for (i = 0; i < nall; i++) if (ALL[i]->id == id) return i; return -1; }
static int cariOpt(int kind, int arg) { int i; for (i = 0; i < nopt; i++) if (opts[i].kind == kind && opts[i].arg == arg) return i; return -1; }
static void mulai(unsigned seed, int umur) {
    gameMulai(seed); gameAwal(); gamePilih(0);
    pl.umur = umur; hari = 1; resetEnergiHarian(&pl); scene = SC_HUB; sp = 0; nopt = 0; bangunOpsi();
}
static void monster(void) {                       /* mulai combat melawan monster (bukan pedagang) */
    int k;
    for (k = 0; k < 2000; k++) { startCombat(-1); if (!tg.pedagang) break; }
    tg.kondisi = K_NORMAL;
}
static void segarkanHub(void) { hari = 1; resetEnergiHarian(&pl); }

/* ================================================================ */
static void uji_input(void) {
    int v = 777;
    bagian("G1. Input: kosong, karakter, negatif, sangat besar");
    CHECK("parse: string kosong ditolak", parseAngka("", 1, 5, &v) == PARSE_KOSONG);
    CHECK("parse: hanya spasi/newline ditolak", parseAngka("  \n", 1, 5, &v) == PARSE_KOSONG);
    CHECK("parse: NULL ditolak", parseAngka(NULL, 1, 5, &v) == PARSE_NULL);
    CHECK("parse: huruf ditolak", parseAngka("abc", 1, 5, &v) == PARSE_BUKAN_ANGKA);
    CHECK("parse: angka+huruf ditolak", parseAngka("12abc", 1, 99, &v) == PARSE_BUKAN_ANGKA);
    CHECK("parse: dua angka ditolak", parseAngka("1 2", 1, 5, &v) == PARSE_BUKAN_ANGKA);
    CHECK("parse: tanda saja ditolak", parseAngka("-", 1, 5, &v) == PARSE_BUKAN_ANGKA);
    CHECK("parse: negatif di luar rentang", parseAngka("-5", 1, 5, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: nol di luar rentang 1..5", parseAngka("0", 1, 5, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: 6 di luar rentang 1..5", parseAngka("6", 1, 5, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: angka raksasa (>long) ditolak", parseAngka("99999999999999999999999999", 1, 5, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: INT_MAX+1 ditolak", parseAngka("2147483648", INT_MIN, INT_MAX, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: INT_MIN-1 ditolak", parseAngka("-2147483649", INT_MIN, INT_MAX, &v) == PARSE_DI_LUAR_RENTANG);
    CHECK("parse: *out tak berubah saat gagal", v == 777);
    CHECK("parse: '3\\n' valid", parseAngka("3\n", 1, 5, &v) == PARSE_OK && v == 3);
    CHECK("parse: batas bawah 1 valid", parseAngka("1", 1, 5, &v) == PARSE_OK && v == 1);
    CHECK("parse: batas atas 5 valid", parseAngka("5", 1, 5, &v) == PARSE_OK && v == 5);
}

static void uji_util(void) {
    int i, ok = 1; char b[8];
    bagian("E. Validasi parameter util/player");
    for (i = 0; i < 2000; i++) { int r = acak(INT_MIN, INT_MAX); (void)r; }
    CHECK("acak(INT_MIN, INT_MAX) tanpa overflow/crash", 1);
    for (i = 0; i < 500; i++) { int r = acak(-3, 3); if (r < -3 || r > 3) ok = 0; }
    CHECK("acak dalam rentang", ok);
    CHECK("acak(5,3) = 5 (rentang terbalik aman)", acak(5, 3) == 5);
    CHECK("batasi rentang terbalik aman", batasi(50, 100, 0) == 50 && batasi(-9, 100, 0) == 0);
    CHECK("tambahJenuh(INT_MAX,1) = INT_MAX", tambahJenuh(INT_MAX, 1) == INT_MAX);
    CHECK("tambahJenuh(INT_MIN,-1) = INT_MIN", tambahJenuh(INT_MIN, -1) == INT_MIN);
    CHECK("salinTeks dst NULL aman", salinTeks(NULL, 8, "x") == 0);
    CHECK("salinTeks kapasitas 0 aman", salinTeks(b, 0, "x") == 0);
    CHECK("salinTeks memotong dengan NUL", salinTeks(b, 4, "abcdefgh") == 3 && b[3] == 0 && strcmp(b, "abc") == 0);
    CHECK("tambahTeks tidak melewati kapasitas", (salinTeks(b, 8, "abcde"), tambahTeks(b, 8, "123456789") <= 7) && b[7] == 0);
    CHECK("tambahTeks dst NULL aman", tambahTeks(NULL, 8, "x") == 0);
}

static void uji_stat(void) {
    Player p; int i;
    bagian("G5-7. HP / Energi / Mental: 0 dan maksimum; integer overflow");
    inisialisasiPlayer(&p);
    ubahStat(&p, STAT_KESEHATAN, INT_MAX);
    CHECK("ubahStat(+INT_MAX) dijepit ke STAT_MAX", p.stat[STAT_KESEHATAN] == STAT_MAX);
    ubahStat(&p, STAT_KESEHATAN, INT_MIN);
    CHECK("ubahStat(INT_MIN) dijepit ke 0 (tanpa overflow)", p.stat[STAT_KESEHATAN] == 0);
    ubahStat(&p, -1, 5); ubahStat(&p, JUMLAH_STAT, 5); ubahStat(&p, 9999, 5);
    CHECK("ubahStat indeks tak valid diabaikan", p.stat[STAT_MENTAL] == 50 && p.stat[STAT_KEKAYAAN] == 10);
    ubahStat(NULL, STAT_KESEHATAN, 5); ubahKarma(NULL, 3); tambahJalur(NULL, 0, 3);
    CHECK("pointer Player NULL tak crash", 1);
    ubahKarma(&p, INT_MAX); CHECK("karma dijepit KARMA_MAX", p.karma == KARMA_MAX);
    ubahKarma(&p, INT_MIN); CHECK("karma dijepit KARMA_MIN", p.karma == KARMA_MIN);
    tambahJalur(&p, 0, INT_MAX); CHECK("jalur dijepit JALUR_MAKS", p.jalur[0] == JALUR_MAKS);
    tambahJalur(&p, -1, 5); tambahJalur(&p, JUMLAH_JALUR, 5);
    CHECK("tambahJalur indeks tak valid diabaikan", jalurTotal(p.jalur) == JALUR_MAKS);
    p.levelEq[EQ_PEDANG] = 99; (void)efekEq(&p, EQ_PEDANG);
    CHECK("efekEq level rusak tak membaca di luar array (ASan)", efekEq(&p, EQ_PEDANG) >= 0);
    CHECK("efekEq indeks tak valid = 0", efekEq(&p, -1) == 0 && efekEq(&p, 77) == 0 && efekEq(NULL, 0) == 0);
    CHECK("setFlag/punyaFlag di luar rentang aman", (setFlag(&p, -1), setFlag(&p, 9999), !punyaFlag(&p, -1) && !punyaFlag(&p, 9999)));
    for (i = 0; i < 10; i++) tambahRamuan(&p, RAMUAN_HEAL, 50);
    CHECK("tambahRamuan dijepit RAMUAN_MAKS", p.ramuan[RAMUAN_HEAL] == RAMUAN_MAKS);
    CHECK("tambahRamuan n negatif / indeks salah = 0", tambahRamuan(&p, RAMUAN_HEAL, -4) == 0 && tambahRamuan(&p, 99, 3) == 0 && tambahRamuan(NULL, 0, 1) == 0);
    CHECK("tambahBahan dijepit BAHAN_MAKS", (tambahBahan(&p, 0, INT_MAX) == BAHAN_MAKS && p.bahan[0] == BAHAN_MAKS));

    inisialisasiPlayer(&p);
    p.stat[STAT_KESEHATAN] = 0;  CHECK("HP 0 -> ending gagal kesehatan", cekGagal(&p) == ENDING_GAGAL_KESEHATAN);
    p.stat[STAT_KESEHATAN] = STAT_MAX; CHECK("HP maks -> tidak gagal", cekGagal(&p) == ENDING_NONE);
    p.stat[STAT_MENTAL] = 0;     CHECK("Mental 0 -> ending gagal mental", cekGagal(&p) == ENDING_GAGAL_MENTAL);
    p.stat[STAT_MENTAL] = STAT_MAX; p.stat[STAT_KEKAYAAN] = 0;
    CHECK("Emas 0 -> ending gagal miskin", cekGagal(&p) == ENDING_GAGAL_MISKIN);
    p.energi = 0; CHECK("energi 0: pakaiEnergi(1) gagal tanpa mengubah energi", pakaiEnergi(&p, 1) == 0 && p.energi == 0);
    p.energi = p.energiMaks; CHECK("energi maks: pakaiEnergi(1) berhasil", pakaiEnergi(&p, 1) == 1 && p.energi == p.energiMaks - 1);
    CHECK("pakaiEnergi biaya negatif tak menambah energi", (p.energi = 1, pakaiEnergi(&p, -5) == 1 && p.energi == 1));
}

static void uji_item(void) {
    Player p; int efek, i; PakaiHasil h;
    bagian("A. Konsumsi item");
    inisialisasiPlayer(&p);
    p.ramuan[RAMUAN_HEAL] = 3; p.stat[STAT_KESEHATAN] = STAT_MAX;
    h = pakaiRamuan(&p, RAMUAN_HEAL, 0, 0, 0, &efek);
    CHECK("heal saat HP penuh ditolak (PAKAI_PENUH)", h == PAKAI_PENUH && p.ramuan[RAMUAN_HEAL] == 3 && efek == 0);
    p.stat[STAT_KESEHATAN] = 90; h = pakaiRamuan(&p, RAMUAN_HEAL, 0, 0, 0, &efek);
    CHECK("heal HP 90: pulih tepat 10, tidak melewati maks", h == PAKAI_OK && p.stat[STAT_KESEHATAN] == STAT_MAX && efek == 10 && p.ramuan[RAMUAN_HEAL] == 2);
    p.stat[STAT_KESEHATAN] = 1; pakaiRamuan(&p, RAMUAN_HEAL, 0, 3, 0, &efek);
    CHECK("heal dengan Akar tingkat 3: +35", p.stat[STAT_KESEHATAN] == 1 + RAMUAN_HEAL_DASAR + 3 * RAMUAN_HEAL_PER_AKAR && efek == 35);
    p.ramuan[RAMUAN_SEGAR] = 2; p.energi = p.energiMaks;
    CHECK("segar saat energi penuh ditolak", pakaiRamuan(&p, RAMUAN_SEGAR, 0, 0, 0, NULL) == PAKAI_PENUH && p.ramuan[RAMUAN_SEGAR] == 2);
    p.energi = p.energiMaks - 1; h = pakaiRamuan(&p, RAMUAN_SEGAR, 0, 0, 0, &efek);
    CHECK("segar kurang 1 energi: +1 saja (tak melewati maks)", h == PAKAI_OK && p.energi == p.energiMaks && efek == 1 && p.ramuan[RAMUAN_SEGAR] == 1);
    p.energi = 0; pakaiRamuan(&p, RAMUAN_SEGAR, 0, 0, 0, &efek);
    CHECK("segar energi 0: +2", p.energi == RAMUAN_SEGAR_ENERGI && efek == 2);
    p.ramuan[RAMUAN_SEGAR] = 1; p.energi = 0; CHECK("segar di tengah combat ditolak (konteks)", pakaiRamuan(&p, RAMUAN_SEGAR, 1, 0, 0, NULL) == PAKAI_KONTEKS);
    p.ramuan[RAMUAN_TENANG] = 2; p.stat[STAT_MENTAL] = STAT_MAX;
    CHECK("tenang saat Mental penuh ditolak", pakaiRamuan(&p, RAMUAN_TENANG, 0, 0, 0, NULL) == PAKAI_PENUH && p.ramuan[RAMUAN_TENANG] == 2);
    p.stat[STAT_MENTAL] = 95; pakaiRamuan(&p, RAMUAN_TENANG, 0, 0, 0, &efek);
    CHECK("tenang Mental 95: +5, tak melewati maks", p.stat[STAT_MENTAL] == STAT_MAX && efek == 5 && p.ramuan[RAMUAN_TENANG] == 1);
    p.stat[STAT_MENTAL] = 0; pakaiRamuan(&p, RAMUAN_TENANG, 0, 0, 0, NULL);
    CHECK("tenang Mental 0: +20", p.stat[STAT_MENTAL] == RAMUAN_TENANG_MENTAL);
    p.ramuan[RAMUAN_DMG] = 2;
    CHECK("kekuatan di luar combat ditolak, stok utuh", pakaiRamuan(&p, RAMUAN_DMG, 0, 0, 0, NULL) == PAKAI_KONTEKS && p.ramuan[RAMUAN_DMG] == 2);
    CHECK("kekuatan di combat berhasil", pakaiRamuan(&p, RAMUAN_DMG, 1, 0, 0, NULL) == PAKAI_OK && p.buffDmg == 1 && p.ramuan[RAMUAN_DMG] == 1);
    CHECK("kekuatan kedua saat buff aktif ditolak (tak bertumpuk)", pakaiRamuan(&p, RAMUAN_DMG, 1, 0, 0, NULL) == PAKAI_SUDAH_AKTIF && p.ramuan[RAMUAN_DMG] == 1);
    p.ramuan[RAMUAN_KARMA] = 2;
    CHECK("keberuntungan pertama berhasil", pakaiRamuan(&p, RAMUAN_KARMA, 0, 0, 0, NULL) == PAKAI_OK && p.buffKarma == RAMUAN_KARMA_BUFF);
    CHECK("keberuntungan kedua saat aktif ditolak", pakaiRamuan(&p, RAMUAN_KARMA, 0, 0, 0, NULL) == PAKAI_SUDAH_AKTIF && p.ramuan[RAMUAN_KARMA] == 1);
    bagian("G8-9. Inventory kosong / item habis / negatif / game over");
    p.ramuan[RAMUAN_HEAL] = 0; p.stat[STAT_KESEHATAN] = 10;
    CHECK("inventory kosong: ditolak (KEHABISAN)", pakaiRamuan(&p, RAMUAN_HEAL, 0, 0, 0, NULL) == PAKAI_KEHABISAN && p.stat[STAT_KESEHATAN] == 10);
    p.ramuan[RAMUAN_HEAL] = -5;
    CHECK("stok negatif diperbaiki ke 0, tidak makin negatif", pakaiRamuan(&p, RAMUAN_HEAL, 0, 0, 0, NULL) == PAKAI_KEHABISAN && p.ramuan[RAMUAN_HEAL] == 0);
    p.ramuan[RAMUAN_HEAL] = 1; CHECK("pemakaian setelah game over ditolak", pakaiRamuan(&p, RAMUAN_HEAL, 0, 0, 1, NULL) == PAKAI_GAME_OVER && p.ramuan[RAMUAN_HEAL] == 1);
    CHECK("indeks ramuan -1 / 99 / NULL ditolak", pakaiRamuan(&p, -1, 0, 0, 0, NULL) == PAKAI_TIDAK_VALID && pakaiRamuan(&p, 99, 0, 0, 0, NULL) == PAKAI_TIDAK_VALID && pakaiRamuan(NULL, 0, 0, 0, 0, NULL) == PAKAI_TIDAK_VALID);
    { int ok = 1; for (i = 0; i < JUMLAH_RAMUAN; i++) if (strlen(pesanPakai(PAKAI_PENUH, i)) == 0 || strlen(pesanPakai(PAKAI_KONTEKS, i)) == 0) ok = 0;
      CHECK("setiap penolakan punya pesan yang jelas", ok && strlen(pesanPakai(PAKAI_KEHABISAN, 0)) > 0 && strlen(pesanPakai(PAKAI_GAME_OVER, 0)) > 0); }

    bagian("A. Konsumsi item lewat alur permainan (menu tas)");
    mulai(11, 20);
    pl.ramuan[RAMUAN_HEAL] = 2; pl.stat[STAT_KESEHATAN] = STAT_MAX;
    ramuanBack = SC_HUB; scene = SC_RAMUAN; bangunOpsi();
    i = cariOpt(KD_SP, SP_PAKAI + RAMUAN_HEAL);
    CHECK("menu tas menampilkan ramuan penyembuh", i >= 0);
    { int len0 = jr.panjang; gamePilih(i);
      CHECK("menu: heal saat HP penuh -> tetap di tas, stok 2", scene == SC_RAMUAN && pl.ramuan[RAMUAN_HEAL] == 2);
      CHECK("menu: pesan penolakan tertulis di buku", jr.panjang > len0 && strstr(jr.teks + len0, "terbuang") != NULL);
      len0 = jr.panjang;
      for (i = 0; i < 200; i++) gamePilih(cariOpt(KD_SP, SP_PAKAI + RAMUAN_HEAL));
      CHECK("menu: 200 penolakan identik tidak memenuhi buku", jr.panjang - len0 < 400 && pl.ramuan[RAMUAN_HEAL] == 2);
      CHECK("menu: penolakan tak memakai giliran/energi", pl.energi == pl.energiMaks); }
    pl.stat[STAT_KESEHATAN] = 50; gamePilih(cariOpt(KD_SP, SP_PAKAI + RAMUAN_HEAL));
    CHECK("menu: heal HP 50 berhasil (+20), stok 1, kembali ke hub", pl.stat[STAT_KESEHATAN] == 70 && pl.ramuan[RAMUAN_HEAL] == 1 && scene == SC_HUB);
    { int st = pl.ramuan[RAMUAN_HEAL]; ramuanBack = SC_HUB; scene = SC_RAMUAN; pl.stat[STAT_KESEHATAN] = 10; bangunOpsi();
      hasil = ENDING_BERTAHAN; gamePilih(0);
      CHECK("setelah game over, gamePilih tidak memproses apa pun", pl.ramuan[RAMUAN_HEAL] == st && pl.stat[STAT_KESEHATAN] == 10); hasil = ENDING_NONE; }
}

static void uji_stack(void) {
    int idx30, idx33, i, e0, len0; int ok = 1;
    bagian("B. Stack, navigasi node, validasi pohon");
    mulai(21, 20);
    idx30 = idxId(30); idx33 = idxId(33);
    CHECK("node uji tersedia (id 30, 33)", idx30 >= 0 && idx33 >= 0 && punyaAnak[idx30]);
    sp = MAXSTK; scene = SC_HUB;
    CHECK("masukNode saat stack penuh dibatalkan (return 0)", masukNode(idx30, "x") == 0);
    CHECK("stack penuh: sp tak berubah & scene tak pindah", sp == MAXSTK && scene == SC_HUB && gstat.nodePenuhDitolak == 1);
    sp = 0;
    CHECK("masukNode indeks -1 ditolak", masukNode(-1, NULL) == 0);
    CHECK("masukNode indeks nall ditolak", masukNode(nall, NULL) == 0);
    CHECK("masukNode indeks INT_MAX ditolak", masukNode(INT_MAX, NULL) == 0);
    CHECK("masukNode indeks INT_MIN ditolak", masukNode(INT_MIN, NULL) == 0);
    CHECK("masukNode tak valid: sp tetap 0, tercatat", sp == 0 && gstat.aksiInvalid >= 4);
    sp = 0; scene = SC_NODE; nopt = 0; bangunOpsi();
    CHECK("bangunNode dengan sp=0 tidak crash & beri jalan keluar", nopt == 1 && opts[0].arg == SP_AMAN);
    sp = -3; scene = SC_NODE; nopt = 0; bangunOpsi();
    CHECK("bangunNode dengan sp negatif aman", nopt >= 1 && sp == 0);
    sp = 1; stk[0] = 99999; scene = SC_NODE; nopt = 0; bangunOpsi();
    CHECK("bangunNode dengan stk[0] tak valid aman", nopt >= 1 && sp == 0);
    sp = 0; scene = SC_NODE; keluarNode();
    CHECK("keluarNode saat sp=0 tidak membuat sp negatif; kembali ke hub", sp == 0 && scene == SC_HUB);
    /* dorong sampai penuh lewat jalur sah */
    sp = 0; scene = SC_HUB;
    for (i = 0; i < MAXSTK + 4; i++) { masukNode(idx30, NULL); if (sp > MAXSTK || sp < 0) ok = 0; }
    CHECK("mendorong node berulang tak pernah melewati MAXSTK", ok && sp == MAXSTK);
    /* parent salah */
    mulai(22, 20); segarkanHub();
    idx30 = idxId(30); stk[0] = idx30; sp = 1; scene = SC_NODE; bangunOpsi();
    e0 = pl.energi; len0 = jr.panjang;
    pilihAksi(idxId(100));                         /* induk 100 = PAGI/akar lain, bukan simpul 30 */
    CHECK("aksi dengan parent salah ditolak: tak ada perubahan keadaan", pl.energi == e0 && jr.panjang == len0 && sp == 1 && scene == SC_NODE);
    mulai(23, 20); segarkanHub();
    { int anak = idxId(31); int len1 = jr.panjang; e0 = pl.energi;
      pilihAksi(anak);                              /* anak simpul 30, tapi dipilih dari hub */
      CHECK("anak simpul dipilih dari hub ditolak", pl.energi == e0 && jr.panjang == len1); }
    pilihAksi(-1); pilihAksi(nall); pilihAksi(INT_MAX); pilihAksi(INT_MIN);
    CHECK("pilihAksi indeks tak valid tidak crash", 1);
    { char lap[16384]; int warn = 0, galat = validasiPohon(lap, (int)sizeof lap, &warn);
      FILE *f = fopen("tests/laporan_pohon.txt", "w"); if (f) { fputs(lap, f); fclose(f); }
      CHECK("validasi otomatis pohon aksi: 0 galat", galat == 0);
      printf("      (%s)\n", strstr(lap, "Ringkasan") ? strstr(lap, "Ringkasan") : "tanpa ringkasan");
      CHECK("jumlah aksi <= MAXAKSI (tak ada yang terpotong diam-diam)", aksiTotal() <= MAXAKSI && gstat.aksiTerpotong == 0);
      galat = validasiFlag(lap, (int)sizeof lap); f = fopen("tests/laporan_flag.txt", "w"); if (f) { fputs(lap, f); fclose(f); }
      CHECK("audit flag: KAWAN_DESA/HUTAN/PASAR berstatus AKTIF",
            (strstr(lap, "KAWAN_DESA") && strstr(strstr(lap, "KAWAN_DESA"), "AKTIF") < strstr(lap, "KAWAN_HUTAN")) &&
            (strstr(lap, "KAWAN_HUTAN") && strstr(strstr(lap, "KAWAN_HUTAN"), "AKTIF") < strstr(lap, "KAWAN_PASAR")) &&
            (strstr(lap, "KAWAN_PASAR") && strstr(strstr(lap, "KAWAN_PASAR"), "AKTIF") < strstr(lap, "LUKA_BERAT")));
      CHECK("audit flag: tidak ada flag DIBACA-TAPI-TAK-PERNAH-DIBERI", strstr(lap, "TAK PERNAH DIBERI") == NULL); (void)galat; }
}

static void uji_journal(void) {
    Journal J; int i, ok = 1, n;
    bagian("D. Journal: kapasitas dan buffer");
    memset(&J, 0, sizeof J);
    jurnalReset(&J);
    CHECK("jurnalReset mengalokasikan buffer awal", J.teks != NULL && J.panjang == 0 && J.kapasitas >= JURNAL_AWAL && J.teks[0] == 0);
    jurnalTulis(&J, "%s", "halo"); jurnalSambung(&J, " dunia");
    CHECK("tulis + sambung benar", strcmp(J.teks, "halo dunia") == 0);
    jurnalTulis(&J, "%s", "baru");
    CHECK("paragraf baru dipisah dua newline", strstr(J.teks, "halo dunia\n\nbaru") != NULL);
    { char panjang[5001]; memset(panjang, 'x', 5000); panjang[5000] = 0; n = J.panjang;
      jurnalSambung(&J, "%s", panjang);
      CHECK("teks 5000 byte tidak terpotong (V5.2 memotong di 1024)", J.panjang == n + 5000 && J.penuh == 0); }
    jurnalReset(&J); jurnalAturBatas(&J, 8192);
    for (i = 0; i < 1000; i++) { jurnalTulis(&J, "baris-%d-%0100d", i, i); if (J.panjang >= J.batas) ok = 0; if (J.teks[J.panjang] != 0) ok = 0; }
    CHECK("1000 tulisan ke buku kecil: panjang tak pernah >= batas, selalu NUL-terminated", ok);
    CHECK("buku penuh: penanda penuh menyala & byte ditolak dihitung", J.penuh == 1 && J.terpotong > 0 && J.ditolak > 0);
    CHECK("catatan 'buku penuh' ditulis tepat satu kali", strstr(J.teks, "Buku catatan sudah penuh") != NULL && strstr(strstr(J.teks, "Buku catatan sudah penuh") + 10, "Buku catatan sudah penuh") == NULL);
    { char *akhir = J.teks + J.panjang - 1; int utuh = 1; (void)akhir;
      for (i = 0; i < J.panjang; i++) if (J.teks[i] == 0) utuh = 0;
      CHECK("tidak ada NUL di tengah teks (tak ada penulisan korup)", utuh); }
    n = J.panjang; jurnalModePenting(&J, 1); jurnalTulis(&J, "ENDING-PENTING");
    CHECK("teks penting tetap tertulis memakai cadangan saat penuh", J.panjang > n && strstr(J.teks, "ENDING-PENTING") && J.panjang < J.batas);
    n = J.panjang; jurnalModePenting(&J, 0); jurnalTulis(&J, "biasa-ditolak");
    CHECK("teks biasa ditolak utuh (tak ada potongan sebagian)", J.panjang == n && strstr(J.teks, "biasa-ditolak") == NULL);
    jurnalReset(&J);
    CHECK("jurnalReset memulihkan keadaan penuh", J.penuh == 0 && J.terpotong == 0 && J.panjang == 0);
    jurnalTulis(NULL, "x"); jurnalSambung(NULL, "x"); jurnalParagraf(NULL); jurnalReset(NULL); jurnalBebas(NULL);
    CHECK("pointer Journal NULL tidak crash", 1);
    jurnalAturBatas(&J, 1); CHECK("batas minimum dijepit (>=64)", J.batas == 64);
    jurnalAturBatas(&J, INT_MAX); CHECK("batas maksimum dijepit JURNAL_MAKS", J.batas == JURNAL_MAKS);
    jurnalBebas(&J);
    CHECK("jurnalBebas melepas memori", J.teks == NULL && J.panjang == 0);

    bagian("D. Journal pada permainan penuh dengan batas kecil");
    mulai(31, 1); jurnalAturBatas(&jr, 12000);
    { int steps = 0; srand(5);
      while (!gameSelesai() && steps < 30000) { if (nopt <= 0) break; gamePilih(rand() % nopt); steps++; }
      CHECK("permainan tetap selesai walau buku penuh", gameSelesai());
      CHECK("buku tidak pernah melewati batas", jr.panjang < jr.batas);
      CHECK("buku penuh terdeteksi & dilaporkan (penuh, terpotong>0)", jr.penuh == 1 && jr.terpotong > 0);
      CHECK("teks ending tetap tertulis (cadangan)", strstr(jr.teks, namaEnding(hasil)) != NULL); }
}

static void uji_combat(void) {
    int hp0, i, ok, mn, hpSebelum, dm;
    bagian("F/G. Combat: menang, kalah, kabur, damai, batal + regenerasi terpusat");

    /* menang tanpa luka -> tak ada pemulihan (tak bisa menghasilkan HP dari nol) */
    mulai(41, 26); monster(); tg.hp = 1; tg.kuat = 4; pl.stat[STAT_KESEHATAN] = 60; hp0 = 60; segarkanHub();
    stepCombat(SP_C_SERANG);
    CHECK("MENANG tanpa luka: combat selesai, hitung menang=1", !combatAktif && gstat.combatMenang == 1);
    CHECK("MENANG tanpa luka: tidak ada pemulihan gratis (HP tetap)", pl.stat[STAT_KESEHATAN] == hp0 && gstat.pulihHP == 0);

    /* menang dengan luka -> pulih terbatas, sekali, tidak melebihi HP awal */
    mulai(42, 26); monster(); tg.hp = 40; tg.kuat = 5; pl.stat[STAT_KESEHATAN] = 100; hp0 = 100; segarkanHub();
    hpSebelum = hp0; ok = 1;
    while (combatAktif) { hpSebelum = pl.stat[STAT_KESEHATAN]; stepCombat(SP_C_SERANG); if (pl.stat[STAT_KESEHATAN] <= 0) { ok = 0; break; } }
    CHECK("MENANG dengan luka: pemulihan diberikan (>0)", ok && gstat.pulihHP > 0);
    CHECK("pemulihan <= PULIH_BIASA_HP + Akar maks", gstat.pulihHP <= PULIH_BIASA_HP + 3 * PULIH_AKAR_PER_TIER);
    CHECK("pemulihan tak pernah menjadikan HP > HP awal combat (anti-farming)", pl.stat[STAT_KESEHATAN] <= hp0);
    { int hpSetelah = pl.stat[STAT_KESEHATAN], pulih0 = gstat.pulihHP; selesaiCombat(CB_MENANG);
      CHECK("selesaiCombat kedua kali tidak memberi pemulihan/hadiah ganda", pl.stat[STAT_KESEHATAN] == hpSetelah && gstat.pulihHP == pulih0 && gstat.combatMenang == 1); }
    (void)hpSebelum;

    /* kalah -> tak ada pemulihan, ending gagal, sebab = musuh */
    mulai(43, 26); monster(); pl.stat[STAT_KESEHATAN] = 1; tg.kuat = 50; segarkanHub();
    i = cariOpt(KD_SP, SP_C_ASESMEN);
    CHECK("opsi mengamati tersedia di combat", i >= 0);
    gamePilih(i);
    CHECK("KALAH: combat berakhir tanpa hadiah/pemulihan", !combatAktif && gstat.combatKalah == 1 && gstat.pulihHP == 0 && pl.stat[STAT_KESEHATAN] == 0);
    CHECK("KALAH: ending gagal kesehatan, sebab = musuh biasa", hasil == ENDING_GAGAL_KESEHATAN && gameSebabKode() == SEBAB_MUSUH && nopt == 0);
    CHECK("KALAH: langkah lanjutan setelah tamat diabaikan", (gamePilih(0), hasil == ENDING_GAGAL_KESEHATAN));

    /* kabur -> tanpa pemulihan */
    mulai(44, 26); setFlag(&pl, FLG_LANGKAH1); setFlag(&pl, FLG_LANGKAH2); setFlag(&pl, FLG_LANGKAH3); pl.karma = KARMA_MAX;
    monster(); tg.hp = 40; tg.kuat = 1; pl.stat[STAT_KESEHATAN] = 70; hp0 = 70; segarkanHub();
    for (i = 0; i < 30 && combatAktif; i++) stepCombat(SP_C_KABUR);
    CHECK("KABUR: berhasil dan combat selesai", !combatAktif && gstat.combatKabur == 1);
    CHECK("KABUR: tidak ada pemulihan, tidak ada hadiah menang", gstat.pulihHP == 0 && gstat.combatMenang == 0 && pl.stat[STAT_KESEHATAN] <= hp0);

    /* damai (bicara) -> tanpa pemulihan */
    mulai(45, 26); pl.karma = KARMA_MAX; monster(); tg.kuat = 1; tg.hp = 40; segarkanHub();
    for (i = 0; i < 60 && combatAktif; i++) stepCombat(SP_C_AKSI);
    CHECK("DAMAI: selesai tanpa pemulihan", !combatAktif && gstat.combatDamai == 1 && gstat.pulihHP == 0 && gstat.combatMenang == 0);

    /* pedagang -> tanpa pemulihan */
    mulai(46, 26); for (i = 0; i < 2000; i++) { startCombat(-1); if (tg.pedagang) break; }
    CHECK("pedagang tersedia untuk uji", tg.pedagang == 1);
    segarkanHub(); stepCombat(SP_C_KABUR);
    CHECK("pedagang: pergi = KABUR tanpa pemulihan", !combatAktif && gstat.pulihHP == 0 && gstat.combatMenang == 0);
    for (i = 0; i < 2000; i++) { startCombat(-1); if (tg.pedagang) break; }
    segarkanHub(); mn = pl.stat[STAT_REPUTASI]; stepCombat(SP_C_SERANG);
    CHECK("pedagang dirampok: bukan kemenangan, tanpa pemulihan", !combatAktif && gstat.combatMenang == 0 && gstat.pulihHP == 0 && pl.stat[STAT_REPUTASI] < mn);

    /* batal */
    mulai(47, 26); monster(); segarkanHub(); mn = pl.stat[STAT_REPUTASI]; hp0 = pl.stat[STAT_KESEHATAN];
    selesaiCombat(CB_BATAL);
    CHECK("BATAL: tanpa hadiah dan tanpa pemulihan", gstat.combatBatal == 1 && gstat.pulihHP == 0 && pl.stat[STAT_REPUTASI] == mn && pl.stat[STAT_KESEHATAN] == hp0 && !combatAktif);
    stepCombat(SP_C_SERANG);
    CHECK("langkah combat setelah selesai (liar) diabaikan", gstat.combatMenang == 0 && gstat.combatKalah == 0);

    /* buff kekuatan tidak berlanjut */
    mulai(48, 26); monster(); pl.buffDmg = 1; tg.hp = 1; segarkanHub(); stepCombat(SP_C_SERANG);
    CHECK("buff kekuatan hilang setelah combat selesai", pl.buffDmg == 0);

    bagian("G. Boss selesai, boss tak bisa dihindari");
    mulai(51, 26); segarkanHub(); startCombat(0); pl.stat[STAT_MENTAL] = 50; hp0 = pl.stat[STAT_KESEHATAN];
    CHECK("boss: combat boss aktif, tier 0", combatAktif && tg.boss == 1 && tg.tier == 0 && tg.hp == BOSS_HP[0]);
    stepCombat(SP_C_KABUR);
    CHECK("boss: KABUR paksa ditolak, tak ada hadiah/flag", combatAktif && !punyaFlag(&pl, FLG_BOS1) && gstat.combatKabur == 0);
    stepCombat(SP_C_AKSI);
    CHECK("boss: bicara paksa ditolak, tak ada hadiah/flag", combatAktif && !punyaFlag(&pl, FLG_BOS1) && gstat.combatDamai == 0);
    CHECK("boss: opsi menu tak menyertakan bicara/kabur", cariOpt(KD_SP, SP_C_AKSI) < 0 && cariOpt(KD_SP, SP_C_KABUR) < 0);
    { int emas0 = pl.stat[STAT_KEKAYAAN], rep0 = pl.stat[STAT_REPUTASI]; pl.stat[STAT_KESEHATAN] = 100; tg.hp = 1; segarkanHub();
      stepCombat(SP_C_SERANG);
      CHECK("boss kalah: flag BOS1 terpasang, reputasi +10, emas +10", punyaFlag(&pl, FLG_BOS1) && pl.stat[STAT_REPUTASI] == (rep0 + 13 > 100 ? 100 : rep0 + 13) && pl.stat[STAT_KEKAYAAN] == (emas0 + 15 > 100 ? 100 : emas0 + 15));   /* + loot kill (rep+3, emas+5) */
      CHECK("boss kalah: Mental pulih +PULIH_BOSS_MENTAL", pl.stat[STAT_MENTAL] == 50 + PULIH_BOSS_MENTAL);
      { int emas1 = pl.stat[STAT_KEKAYAAN], men1 = pl.stat[STAT_MENTAL]; selesaiCombat(CB_MENANG);
        CHECK("boss: hadiah tak bisa diklaim dua kali", pl.stat[STAT_KEKAYAAN] == emas1 && pl.stat[STAT_MENTAL] == men1); } }
    mulai(52, 26); segarkanHub(); startCombat(99);
    CHECK("startCombat(99) dijepit ke boss terakhir", tg.boss && tg.tier == BOSS_JUMLAH - 1);
    mulai(53, 26); segarkanHub(); startCombat(-7);
    CHECK("startCombat(-7) menjadi encounter biasa", !tg.boss);
    mulai(54, 16); bossDone = 0; hari = 6; yearEnd();
    CHECK("akhir tahun umur 16 memicu boss tier 0 (sekali)", combatAktif && tg.boss && tg.tier == 0 && bossDone == 1);

    bagian("F. Eksploitasi regenerasi: 400 combat berurutan");
    mulai(61, 26); pl.levelEq[EQ_ZIRAH] = 3; pl.levelEq[EQ_PEDANG] = 3; ok = 1; dm = 0;
    for (i = 0; i < 400; i++) {
        int awal;
        segarkanHub(); pl.stat[STAT_KESEHATAN] = 60; awal = 60;
        monster(); tg.hp = acak(25, 40); tg.kuat = acak(3, 6);
        { int g = 0; while (combatAktif && g++ < 50) stepCombat(SP_C_SERANG); }
        if (pl.stat[STAT_KESEHATAN] > awal) ok = 0;
        if (pl.stat[STAT_KESEHATAN] <= 0) break;
        dm++;
    }
    CHECK("400 combat menang berturut-turut: HP tak pernah naik di atas HP awal combat", ok && dm == 400);
}

static void uji_ending(void) {
    Player p; int j, e, ok = 1;
    bagian("G. Seluruh kondisi ending");
    for (j = 0; j < JUMLAH_JALUR; j++) {
        char nama[64];
        inisialisasiPlayer(&p); p.umur = UMUR_MIN_MENANG; p.stat[STAT_KESEHATAN] = 60; p.stat[STAT_MENTAL] = 60;
        p.jalur[j] = JALUR_ENDING_MIN;
        snprintf(nama, sizeof nama, "ending jalur %s dapat dicapai", JALUR_SINGKAT[j]);
        CHECK(nama, cekMenang(&p) == (Ending)(ENDING_JALUR_AWAL + j));
    }
    inisialisasiPlayer(&p); p.umur = UMUR_MIN_MENANG;
    p.stat[STAT_REPUTASI] = 70; p.stat[STAT_KESEHATAN] = 45; p.stat[STAT_MENTAL] = 45; p.stat[STAT_KEKAYAAN] = 45;
    CHECK("ending Komunitas dapat dicapai", cekMenang(&p) == ENDING_KOMUNITAS);
    inisialisasiPlayer(&p); p.umur = UMUR_MIN_MENANG;
    for (j = 0; j < JUMLAH_STAT; j++) { p.stat[j] = 55; }
    CHECK("ending Mandiri dapat dicapai", cekMenang(&p) == ENDING_MANDIRI);
    inisialisasiPlayer(&p); p.umur = UMUR_MIN_MENANG;
    CHECK("ending Bertahan dapat dicapai", cekMenang(&p) == ENDING_BERTAHAN);
    p.umur = UMUR_MIN_MENANG - 1; CHECK("umur < 106: belum menang", cekMenang(&p) == ENDING_NONE);
    for (e = 1; e < (int)ENDING_JUMLAH; e++) {
        mulai(100u + (unsigned)e, 20);
        pl.stat[STAT_KESEHATAN] = 40;
        akhiriGame((Ending)e);
        if (hasil != (Ending)e || nopt != 0 || strlen(namaEnding((Ending)e)) == 0 || strlen(teksEnding((Ending)e)) == 0 || !strstr(jr.teks, namaEnding((Ending)e))) ok = 0;
        if (gameSelesai() == 0) ok = 0;
    }
    CHECK("akhiriGame menulis judul+teks untuk seluruh 12 ending dan menutup pilihan", ok);
    mulai(120, 20); pl.stat[STAT_MENTAL] = 0; gamePilih(0);
    CHECK("alur nyata: Mental 0 setelah langkah -> ending gagal mental (sebab tekanan batin)", hasil == ENDING_GAGAL_MENTAL && gameSebabKode() == SEBAB_MENTAL);
    mulai(121, 20); pl.stat[STAT_KEKAYAAN] = 0; scene = SC_PASAR; bangunOpsi(); gamePilih(cariOpt(KD_SP, SP_PASAR_TOKO));
    CHECK("alur nyata: Emas 0 -> ending miskin", hasil == ENDING_GAGAL_MISKIN && gameSebabKode() == SEBAB_BIAYA);
}

static void uji_flag(void) {
    int i, a, ok;
    bagian("C. Flag pertemanan dan loot bahan");
    mulai(71, 20); CHECK("harga ramuan tanpa Kawan Pasar = dasar", harga(6) == 6);
    setFlag(&pl, FLG_KAWAN_PASAR); CHECK("Kawan Pasar: diskon 1 g", harga(6) == 5);
    pl.stat[STAT_KESEHATAN] = 50; setFlag(&pl, FLG_KANTONG1); CHECK("Kawan Pasar + Kantong 1: diskon bertumpuk, minimal 1 g", harga(6) == 4 && harga(1) == 1);
    /* Kawan Desa: pemulihan akhir tahun +2 */
    mulai(72, 26); bossDone = 1; pl.stat[STAT_KESEHATAN] = 40; hari = 6; yearEnd(); a = pl.stat[STAT_KESEHATAN];
    mulai(72, 26); bossDone = 1; pl.stat[STAT_KESEHATAN] = 40; setFlag(&pl, FLG_KAWAN_DESA); hari = 6; yearEnd();
    CHECK("Kawan Desa: pemulihan akhir tahun +KAWAN_DESA_PULIH", pl.stat[STAT_KESEHATAN] == a + KAWAN_DESA_PULIH);
    /* flag didapat lewat kejadian cerita */
    ok = 0;
    for (i = 0; i < 40 && !ok; i++) {
        mulai(900u + (unsigned)i, 26); stk[0] = idxId(706); sp = 1; scene = SC_NODE; nopt = 0; bangunOpsi();
        gamePilih(cariOpt(KD_AKSI, idxId(707)));
        ok = punyaFlag(&pl, FLG_KAWAN_DESA);
    }
    CHECK("membantu anak hilang (707) memberi FLG_KAWAN_DESA + pengumuman", ok && strstr(jr.teks, "Warga desa kini menganggapku kawan"));
    ok = 0;
    for (i = 0; i < 80 && !ok; i++) {
        mulai(1000u + (unsigned)i, 26); stk[0] = idxId(740); sp = 1; scene = SC_NODE; nopt = 0; bangunOpsi();
        gamePilih(cariOpt(KD_AKSI, idxId(741)));
        ok = punyaFlag(&pl, FLG_KAWAN_HUTAN);
    }
    CHECK("melepas hewan terjerat (741) dapat memberi FLG_KAWAN_HUTAN", ok);
    ok = 0;
    for (i = 0; i < 80 && !ok; i++) {
        mulai(1100u + (unsigned)i, 26); stk[0] = idxId(749); sp = 1; scene = SC_NODE; nopt = 0; bangunOpsi();
        gamePilih(cariOpt(KD_AKSI, idxId(750)));
        ok = punyaFlag(&pl, FLG_KAWAN_PASAR);
    }
    CHECK("membantu gerobak pedagang (750) dapat memberi FLG_KAWAN_PASAR", ok);
    /* L_BAHAN */
    CHECK("loot L_BAHAN dipakai oleh aksi 34 (tidak lagi yatim)", aksiCariId(34) && aksiCariId(34)->loot == L_BAHAN);
    mulai(73, 26); { const Aksi *a34 = aksiCariId(34); int sum0 = pl.bahan[0] + pl.bahan[1] + pl.bahan[2]; note[0] = 0; jarahan(a34);
      CHECK("jarahan L_BAHAN menambah 1-2 bahan nyata ke inventory", (pl.bahan[0] + pl.bahan[1] + pl.bahan[2]) - sum0 >= 1 && (pl.bahan[0] + pl.bahan[1] + pl.bahan[2]) - sum0 <= 2); }
    mulai(74, 26); pl.bahan[0] = pl.bahan[1] = pl.bahan[2] = BAHAN_MAKS; note[0] = 0; jarahan(aksiCariId(34));
    CHECK("jarahan saat tas penuh: tidak melewati BAHAN_MAKS", pl.bahan[0] <= BAHAN_MAKS && pl.bahan[1] <= BAHAN_MAKS && pl.bahan[2] <= BAHAN_MAKS);
    mulai(75, 26); pl.ramuan[0] = RAMUAN_MAKS; pl.stat[STAT_KEKAYAAN] = 50; scene = SC_TOKO; bangunOpsi();
    { int emas0 = pl.stat[STAT_KEKAYAAN]; stepToko(0);
      CHECK("beli ramuan saat tas penuh ditolak tanpa memotong emas", pl.ramuan[0] == RAMUAN_MAKS && pl.stat[STAT_KEKAYAAN] == emas0); }
}

static void uji_args(void) {
    int i, r;
    bagian("E/G. Parameter tidak valid ke API");
    mulai(81, 20);
    gamePilih(-1); gamePilih(nopt); gamePilih(nopt + 1000); gamePilih(INT_MAX); gamePilih(INT_MIN);
    CHECK("gamePilih dengan indeks tak valid tidak mengubah keadaan/crash", nopt > 0 && !gameSelesai());
    r = jr.panjang;
    pilihSp(-1, "x"); pilihSp(0, "x"); pilihSp(9999, "x"); pilihSp(INT_MAX, "x"); pilihSp(INT_MIN, "x");
    pilihSp(SP_PAKAI + JUMLAH_RAMUAN, "x"); pilihSp(SP_TEMPA + JUMLAH_EQ, "x"); pilihSp(SP_BELI + 50, "x");
    CHECK("pilihSp dengan kode tak dikenal/di luar rentang tidak crash (ASan)", 1);
    scene = SC_HUB; pilihSp(SP_PAKAI + RAMUAN_HEAL, "x");
    CHECK("pakai ramuan di luar scene tas diabaikan (tak crash)", jr.panjang >= r);
    mulai(82, 20); pl.ramuan[RAMUAN_HEAL] = 1; pl.stat[STAT_KESEHATAN] = 10; scene = SC_HUB; { int st = pl.ramuan[RAMUAN_HEAL]; pilihSp(SP_PAKAI + RAMUAN_HEAL, "x");
      CHECK("kode pakai-ramuan di scene salah: stok & HP utuh", pl.ramuan[RAMUAN_HEAL] == st && pl.stat[STAT_KESEHATAN] == 10); }
    scene = SC_TEMPA; stepTempa(-1); stepTempa(JUMLAH_EQ); stepTempa(INT_MAX);
    CHECK("stepTempa indeks tak valid aman", 1);
    scene = SC_TOKO; stepToko(-1); stepToko(INT_MAX);
    CHECK("stepToko indeks tak valid aman", 1);
    (void)i;
}

static void uji_simulasi(void) {
    int r, steps, selesai = 0, kosong = 0, total = 300, strat;
    bagian("G. Simulasi otomatis: tidak macet, tidak ada opsi kosong, tidak ada softlock");
    for (strat = 0; strat < 2; strat++) {
        selesai = 0; kosong = 0;
        for (r = 0; r < total; r++) {
            gameMulai(5000u + (unsigned)r + (unsigned)strat * 1000u); gameAwal(); steps = 0; srand(7u + (unsigned)r);
            while (!gameSelesai() && steps < 20000) {
                if (nopt <= 0) { kosong++; break; }
                if (strat == 0) gamePilih(rand() % nopt);
                else gamePilih(rand() % (nopt + 12) - 6);        /* fuzz: termasuk indeks tak valid */
                steps++;
                if (sp < 0 || sp > MAXSTK) { kosong += 1000; break; }
            }
            if (gameSelesai()) selesai++;
        }
        CHECK(strat == 0 ? "300 kehidupan acak: semuanya selesai (tak ada infinite loop)" : "300 kehidupan fuzz (indeks liar): semuanya selesai", selesai == total);
        CHECK(strat == 0 ? "300 kehidupan acak: opsi tak pernah kosong, sp selalu valid" : "300 kehidupan fuzz: opsi tak pernah kosong, sp selalu valid", kosong == 0);
    }
    { int hub_ok = 1, u; static const int umur[] = { 1, 5, 6, 11, 16, 26, 46, 86, 101 };
      for (u = 0; u < (int)(sizeof umur / sizeof umur[0]); u++) { mulai(300u + (unsigned)u, umur[u]); if (nopt <= 0) hub_ok = 0; }
      CHECK("hub tidak pernah kosong di semua rentang umur", hub_ok); }
}

int main(void) {
    printf("=== Uji otomatis Kisah di Tanah Perbatasan V5.3 ===\n");
    uji_input(); uji_util(); uji_stat(); uji_item(); uji_stack(); uji_journal();
    uji_combat(); uji_ending(); uji_flag(); uji_args(); uji_simulasi();
    bagian("NOT TESTED (di luar lingkungan uji ini)");
    NOT_TESTED("book.c (jendela Win32 GDI): pagination, animasi, klik kartu", "butuh Windows + MinGW; uji manual: jalankan kisah.exe, mainkan 1 kehidupan, baca ulang dengan PgUp/PgDn");
    NOT_TESTED("build.bat / Dev-C++ (SO.dev) dengan MinGW", "tidak ada Windows di lingkungan uji; bangun dengan build.bat dan laporkan galat bila ada");
    NOT_TESTED("masukan keyboard interaktif pada terminal sungguhan", "konsol diuji lewat pipa (make test-konsol), bukan TTY interaktif");
    NOT_TESTED("validator mendeteksi galat pada data rusak", "tabel aksi bertipe const; uji negatif butuh tabel palsu terpisah");
    gameBersihkan();
    printf("\n==== RINGKASAN: PASS %d | FAIL %d | NOT TESTED %d ====\n", nPass, nFail, nNot);
    return nFail != 0;
}

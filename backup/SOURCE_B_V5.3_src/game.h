#ifndef V5_GAME_H
#define V5_GAME_H

/* Mesin permainan: tidak tahu apa-apa soal layar. UI cukup membaca `jr` (buku),
 * `opts` (kartu pilihan) dan status di bawah, lalu memanggil gamePilih(). */

#include "player.h"
#include "journal.h"
#include "ending.h"
#include "aksi.h"

#define MAXOPT 96

typedef struct {
    char label[160];     /* kalimat di kartu (huruf kecil di awal; UI yang mengkapitalkan) */
    int vibe;            /* VIBE_* untuk coretan kartu */
    int kind, arg;       /* internal */
} Opt;

extern Player pl;
extern Journal jr;
extern Opt opts[MAXOPT];
extern int nopt;
extern int hari;         /* 1..3 Hari Aksi, 4..5 Hari Acak, 6 = akhir tahun */
extern int cuaca;        /* CUACA_* */
extern int bg;           /* BG_* latar saat ini */
extern Ending hasil;     /* ENDING_NONE selama permainan berjalan */

/* Statistik kejadian (untuk uji dan simulasi). Direset tiap gameMulai. */
typedef struct {
    int combatMulai, combatMenang, combatKalah, combatKabur, combatDamai, combatBatal;
    int pulihHP, pulihMental;            /* total pemulihan pasca-combat yang benar-benar diberikan */
    int dmgMusuh, dmgBoss;               /* damage yang diterima pemain */
    int ramuanDipakai, ramuanDitolak;
    int menangBiasa, menangBoss, dmgMenangBiasa, dmgMenangBoss;   /* damage diterima pada combat yang dimenangkan */
    int nodePenuhDitolak, aksiInvalid, aksiTerpotong;
} GameStat;

enum { SEBAB_NONE, SEBAB_MUSUH, SEBAB_BOSS, SEBAB_AKSI, SEBAB_BIAYA, SEBAB_MENTAL, SEBAB_JUMLAH };

const GameStat *gameStatistik(void);
int gameSebabKode(void);               /* SEBAB_* penyebab ending gagal; SEBAB_NONE bila tidak gagal */
const char *gameSebabAkhir(void);
void gameBersihkan(void);              /* lepaskan memori jurnal (akhir program) */

void gameMulai(unsigned seed);     /* siapkan permainan baru */
void gameAwal(void);               /* tulis prolog dan siapkan kartu pertama */
void gamePilih(int i);             /* jalankan kartu opts[i] */
int gameSelesai(void);
const char *namaCuaca(int c);

#endif

/* Versi teks dari Kisah di Tanah Perbatasan: mesin yang sama, tanpa jendela.
 * Ketik nomor pilihan, 'm' = pilihan lainnya, 'q' = keluar.
 * V5.3: masukan divalidasi (kosong, huruf, negatif, angka raksasa, baris terlalu panjang). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "game.h"
#include "util.h"

#define PER_HAL 8
#define BUF_MASUKAN 64

/* Baca satu baris. Sisa baris yang melebihi buffer dibuang agar tak bocor ke masukan berikutnya.
 * 0 = EOF/galat baca. */
static int bacaBaris(char *buf, int kap) {
    size_t n;
    if (!fgets(buf, kap, stdin)) return 0;
    n = strlen(buf);
    if (n > 0 && buf[n - 1] != '\n' && !feof(stdin)) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    return 1;
}

int main(void) {
    int cetak = 0, hal = 0, i, n, first, last, kode;
    char buf[BUF_MASUKAN];
    gameMulai((unsigned)time(NULL));
    gameAwal();
    printf("=== KISAH DI TANAH PERBATASAN ===\n\n");
    while (1) {
        /* cetak teks buku yang baru */
        if (jr.teks && jr.panjang > cetak) fwrite(jr.teks + cetak, 1, (size_t)(jr.panjang - cetak), stdout);
        cetak = jr.panjang;
        printf("\n");
        if (gameSelesai()) {
            printf("\n(Tamat. Terima kasih sudah bermain.)\n");
            if (jr.penuh) printf("(Catatan: buku sudah penuh; %d byte kejadian tidak tertulis.)\n", jr.terpotong);
            gameBersihkan();
            return 0;
        }
        printf("\n[Umur %d | Hari %d/5 | %s | Kes %d Men %d Emas %d Rep %d | Karma %d | Energi %d/%d]\n",
               pl.umur, hari > 5 ? 5 : hari, namaCuaca(cuaca), pl.stat[0], pl.stat[1], pl.stat[2], pl.stat[3],
               pl.karma, pl.energi, pl.energiMaks);
        printf("[Jalur: Pedang %d Akar %d Kertas %d Kantong %d Langkah %d Lentera %d]\n",
               pl.jalur[0], pl.jalur[1], pl.jalur[2], pl.jalur[3], pl.jalur[4], pl.jalur[5]);
        while (1) {
            first = hal * PER_HAL;
            if (first >= nopt) { hal = 0; first = 0; }
            last = first + PER_HAL < nopt ? first + PER_HAL : nopt;
            for (i = first; i < last; i++) {
                strncpy(buf, opts[i].label, sizeof buf - 1); buf[sizeof buf - 1] = 0;
                buf[0] = (char)toupper((unsigned char)buf[0]);
                printf("  %d. %s%s\n", i - first + 1, buf, strlen(opts[i].label) >= sizeof buf - 1 ? "..." : "");
            }
            if (nopt > PER_HAL) printf("  m. pilihan lainnya (%d/%d)\n", hal + 1, (nopt + PER_HAL - 1) / PER_HAL);
            printf("> ");
            fflush(stdout);
            if (!bacaBaris(buf, (int)sizeof buf)) { gameBersihkan(); return 0; }
            { char *p = buf; while (*p && isspace((unsigned char)*p)) p++;
              if (tolower((unsigned char)*p) == 'q' && (p[1] == 0 || isspace((unsigned char)p[1]))) { gameBersihkan(); return 0; }
              if (tolower((unsigned char)*p) == 'm' && (p[1] == 0 || isspace((unsigned char)p[1]))) { hal++; continue; } }
            kode = parseAngka(buf, 1, last - first, &n);
            if (kode == PARSE_OK) { gamePilih(first + n - 1); hal = 0; break; }
            printf("%s Masukkan angka 1-%d.\n", pesanParse(kode), last - first);
        }
        printf("\n");
    }
}

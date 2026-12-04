#ifndef V5_UTIL_H
#define V5_UTIL_H

#include <stddef.h>

/* Hasil parseAngka */
enum { PARSE_OK = 0, PARSE_NULL, PARSE_KOSONG, PARSE_BUKAN_ANGKA, PARSE_DI_LUAR_RENTANG };

int acak(int min, int max);
int batasi(int v, int lo, int hi);
int peluang(int persen);
int salinTeks(char *dst, int kapasitas, const char *src);
int tambahTeks(char *dst, int kapasitas, const char *src);

/* a + b tanpa overflow int: hasil dijenuhkan di INT_MIN / INT_MAX. */
int tambahJenuh(int a, int b);

/* Baca bilangan bulat dari teks masukan pengguna. Spasi/baris baru di tepi diabaikan.
 * Menolak: NULL, kosong, bukan angka (ada karakter lain), di luar [lo, hi], dan
 * angka yang melampaui rentang int. *out hanya diubah bila hasilnya PARSE_OK. */
int parseAngka(const char *s, int lo, int hi, int *out);
const char *pesanParse(int kode);

#endif

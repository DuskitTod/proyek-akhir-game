#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>
#include <ctype.h>
#include "util.h"

int acak(int min, int max) {
    long long span;
    if (max <= min) return min;
    span = (long long)max - (long long)min + 1;           /* tak overflow di 64 bit */
    return (int)((long long)min + (long long)rand() % span);
}

int batasi(int v, int lo, int hi) {
    if (lo > hi) { int t = lo; lo = hi; hi = t; }
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int peluang(int persen) {
    if (persen <= 0) return 0;
    if (persen >= 100) return 1;
    return acak(1, 100) <= persen;
}

int salinTeks(char *dst, int kapasitas, const char *src) {
    int n;
    if (!dst || kapasitas <= 0) return 0;
    if (!src) { dst[0] = 0; return 0; }
    n = (int)strlen(src);
    if (n >= kapasitas) n = kapasitas - 1;
    memcpy(dst, src, (size_t)n);
    dst[n] = 0;
    return n;
}

int tambahTeks(char *dst, int kapasitas, const char *src) {
    int n;
    if (!dst || kapasitas <= 0) return 0;
    n = (int)strlen(dst);
    if (n >= kapasitas) return n;                         /* dst tak berakhir dalam kapasitas */
    if (!src) return n;
    return n + salinTeks(dst + n, kapasitas - n, src);
}

int tambahJenuh(int a, int b) {
    if (b > 0 && a > INT_MAX - b) return INT_MAX;
    if (b < 0 && a < INT_MIN - b) return INT_MIN;
    return a + b;
}

int parseAngka(const char *s, int lo, int hi, int *out) {
    char *akhir;
    long v;
    if (!s) return PARSE_NULL;
    while (*s && isspace((unsigned char)*s)) s++;
    if (!*s) return PARSE_KOSONG;
    errno = 0;
    v = strtol(s, &akhir, 10);
    if (akhir == s) return PARSE_BUKAN_ANGKA;
    while (*akhir && isspace((unsigned char)*akhir)) akhir++;
    if (*akhir) return PARSE_BUKAN_ANGKA;                 /* "12abc", "3 4" */
    if (errno == ERANGE || v < (long)INT_MIN || v > (long)INT_MAX) return PARSE_DI_LUAR_RENTANG;
    if (v < (long)lo || v > (long)hi) return PARSE_DI_LUAR_RENTANG;
    if (out) *out = (int)v;
    return PARSE_OK;
}

const char *pesanParse(int kode) {
    switch (kode) {
    case PARSE_OK:              return "";
    case PARSE_NULL:            return "Masukan tidak terbaca.";
    case PARSE_KOSONG:          return "Masukan kosong.";
    case PARSE_BUKAN_ANGKA:     return "Itu bukan angka.";
    case PARSE_DI_LUAR_RENTANG: return "Angka di luar pilihan yang tersedia.";
    }
    return "Masukan tidak valid.";
}

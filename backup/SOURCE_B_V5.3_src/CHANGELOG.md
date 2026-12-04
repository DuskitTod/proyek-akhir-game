# Changelog

## V5.3 — Bug Fix & Stability
### Diperbaiki
- Ramuan terpakai sia-sia saat HP/energi/mental penuh, atau buff sudah aktif (stok kini hanya berkurang bila berhasil).
- `masukNode()` diam-diam gagal saat stack penuh tetapi tetap pindah scene (parent salah) → kini dibatalkan aman.
- `bangunNode()` mengakses `stk[sp-1]` tanpa cek `sp>0`.
- `SP_KEMBALI` menurunkan `sp` langsung → fungsi `keluarNode()` dengan validasi.
- `stepToko(-1)` / indeks di luar batas mengakses `ramuan[-1]` (ditemukan UBSan).
- Boss dapat "dibujuk" atau "ditinggalkan" lewat pemanggilan paksa dan memberi hadiah boss tanpa menang.
- Hadiah combat tidak terpusat → `selesaiCombat()` satu pintu, idempoten.
- Journal membuang teks diam-diam saat penuh; `para/baris/sambung` memotong di 700 byte; `jurnalTulis` di 1024 byte.
- `atoi()` pada masukan konsol sangat besar (perilaku tak terdefinisi); sisa baris panjang bocor ke masukan berikutnya.
- Tumpukan ramuan/bahan tanpa batas (potensi integer overflow); aritmetika stat tanpa jenuh.
- `FLG_KAWAN_*` tak pernah diberikan; `L_BAHAN` tak pernah dipakai.
### Ditambah
- `item.c/h`, `validasi.c/h`, regenerasi pasca-combat terpusat, statistik kejadian (`gameStatistik`), penyebab kegagalan (`gameSebabAkhir`).
- `tests/test_v53.c` (180 pemeriksaan), `Makefile`, bot simulasi 4 strategi.
### Tidak berubah
- Seluruh cerita, jalur, event, outcome, ending, toko/bengkel, UI `book.c`.

## V5.2
Lihat `../V5.2_backup/README.md`.

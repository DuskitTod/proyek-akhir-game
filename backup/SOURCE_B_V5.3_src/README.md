# Kisah di Tanah Perbatasan — V5.3 (Bug Fix & Stability)

Dasar: V5.2 (disimpan utuh di `../V5.2_backup/`). Tidak ada fitur, cerita, jalur, event, outcome, atau
mekanisme V5.2 yang dihapus. V5.3 hanya memperbaiki bug, menambah validasi, dan menambah pengujian.

## Cara build
| Tujuan | Perintah |
|---|---|
| Versi teks (semua OS) | `make konsol && ./konsol` |
| Bot simulasi | `make sim && ./sim 1000 hati` (strategi: `hati`, `belanja`, `acak`, `fuzz`, atau `0..5` = memburu jalur) |
| **Uji otomatis** (ASan+UBSan) | `make test` |
| Simulasi dengan sanitizer | `make sim-asan` |
| Uji masukan konsol buruk | `make test-konsol` |
| Jendela Windows | `build.bat` (MinGW-w64) atau `make win` |

Kompilasi memakai `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`: **0 warning**.

## Ringkasan perubahan (detail di `CHANGELOG.md` dan `docs/LAPORAN_BUG.md`)
- **Item**: modul baru `item.c/h`. Ramuan hanya terpakai bila ada efek nyata; penolakan punya pesan; stok tak pernah negatif; ditolak setelah tamat.
- **Stack/pohon aksi**: `masukNode()` gagal dengan aman saat penuh; `keluarNode()` baru; parent dan syarat dicek sebelum aksi dijalankan; validator otomatis `validasi.c`.
- **Flag**: `FLG_KAWAN_DESA/HUTAN/PASAR` kini diberikan oleh kejadian cerita dan punya bonus nyata; `L_BAHAN` dipakai aksi 34. Flag penanda progres dipertahankan (lihat `docs/laporan_flag` di `LAPORAN_BUG.md`).
- **Journal**: buffer dinamis sampai 1 MiB, cek kapasitas sebelum tulis, tak ada pemotongan diam-diam, cadangan 4 KB khusus ending, penghitung teks yang ditolak.
- **Validasi parameter**: pointer NULL, indeks, aritmetika jenuh (tanpa integer overflow), batas inventory 99, parser angka aman.
- **Regenerasi pasca-combat**: satu pintu `selesaiCombat()`; lihat aturan di bawah.
- **Pengujian**: `tests/test_v53.c` (180 PASS / 0 FAIL / 4 NOT TESTED).

## Aturan combat (V5.3)
V5.2 tidak punya regenerasi pasca-combat (hanya pemulihan tahunan +10 HP), jadi aturan ini baru dan diukur dari simulasi
(damage rata-rata combat yang dimenangkan: musuh biasa 5,6–9,4; boss 46–67).

| Hasil | Hadiah/pemulihan |
|---|---|
| Menang (musuh biasa) | loot lama + pulih **min(3 + tingkat Akar, damage yang diterima di combat itu)** HP |
| Menang (boss) | hadiah boss lama + pulih min(12 + Akar, damage diterima) HP dan **+6 Mental**, flag `FLG_BOS*` |
| Kalah | tidak ada; permainan tamat |
| Kabur / Damai (bicara, dagang) / Dirampok pedagang / Batal | tidak ada pemulihan |
| Energi | tidak pernah dipulihkan oleh combat (akan menjadi energi gratis) |

Anti-eksploit: pemulihan tidak pernah melebihi luka dari pertarungan itu, jadi menang berulang tak bisa menghasilkan HP bersih
(diuji: 400 combat berturut-turut dengan perlengkapan maksimum). `selesaiCombat()` idempoten: hadiah tak bisa diklaim dua kali.
Boss tak bisa diajak bicara atau ditinggalkan, termasuk lewat pemanggilan paksa.

## Bonus Kawan (flag pertemanan)
| Flag | Didapat dari | Efek |
|---|---|---|
| `FLG_KAWAN_DESA` | membantu anak hilang (aksi 707) | pemulihan akhir tahun +2 |
| `FLG_KAWAN_HUTAN` | melepaskan hewan terjerat (741, sukses) | kabur +10 |
| `FLG_KAWAN_PASAR` | membantu gerobak pedagang (750, sukses) | harga toko −1 g (bertumpuk dengan Kantong, min 1) |

## Status pengujian
Lihat `docs/LAPORAN_PENGUJIAN.md`. **`book.c` (jendela Win32) tetap belum pernah dijalankan** karena tidak ada Windows di
lingkungan pengembangan ini. Ia kompatibel secara sumber (hanya memakai `jr.teks`/`jr.panjang`), tetapi tandanya NOT TESTED.

## Batasan yang disengaja (untuk V5.4)
- Boss adalah penyebab kegagalan dominan (≈83% kegagalan bot hati-hati). Balancing boss/ekonomi ada di V5.4, bukan V5.3.

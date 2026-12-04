# LAPORAN PENGUJIAN (build 1.0.0-alpha.1)

Jalankan ulang: `make test` (atau `sh tests/run_all.sh`). Status: **PASS**, **FAIL**, **NOT TESTED**, **NOT IMPLEMENTED**.
Lingkungan uji: Linux, gcc 13, tanpa raylib dan tanpa Windows; frontend diuji lewat *stub raylib* yang menjalankan kode render/animasi/UI sungguhan dan merekam perintah gambar.

## Hasil ringkas (run terakhir)
| Uji | Hasil |
|---|---|
| Kompilasi `-Wall -Wextra -Wpedantic`: konsol, `NO_V53`, `NO_V53+NO_DUSKIT`, GFX+stub | PASS (0 warning dari kode baru; satu warning `system()` di `util.c` berasal dari kode asli) |
| Unit modul hasil integrasi (ASan+UBSan) | PASS — 287 pengecekan, 0 gagal |
| Simulasi gameplay 8 kebijakan (ASan+UBSan) | PASS — 0 softlock, 0 pelanggaran invarian |
| Simulasi resmi 400 game × 2 versi | PASS — 0 softlock, 0 invarian; cakupan 142/159 aksi (89%) |
| Paritas `NO_V53+NO_DUSKIT` ≡ kode ASLI V0.0.0.3 (byte-per-byte) | PASS — 20/20 (run_all), 40/40 (sesi sebelumnya) |
| Paritas konsol ≡ jembatan thread GFX, V5.3+Duskit aktif | PASS — 15/15 acak, 15/15 pemain waras, 8/8 + 6/6 langsung ke Duskit |
| Frontend penuh vs stub raylib + bot (ASan+UBSan), umur 1/16/46/86/106 + Esc + J | PASS |
| Baseline V5.3 asli (`make test` V5.3, sebelum integrasi) | 180 PASS / 0 FAIL / 4 NOT TESTED (bagian Win32 `book.c`) |

## Daftar wajib (Bagian 17 prompt)
| # | Item | Status | Catatan |
|---|---|---|---|
| 1 | Build dari awal | PASS | gcc; Makefile diuji dengan flag yang sama |
| 2 | Build console | PASS | `make console` |
| 3 | Build raylib **asli** | **NOT TESTED** | hanya terhadap stub; versi sebelumnya berhasil Anda build di Windows (raylib 6.2) |
| 4 | Paritas yang ada | PASS | dua mode |
| 5 | Automated test V5.3 relevan | PASS (diadaptasi) | test V5.3 bersifat white-box atas `game.c` V5.3 (tidak ikut); asersi relevan (util, item, journal, validasi, ending, flag, jalur) ditulis ulang di `test_integrasi.c` |
| 6 | Test baru | PASS | `test_integrasi.c`, `sim_gameplay.c` |
| 7 | Simulasi gameplay | PASS | 800 game |
| 8 | Simulasi combat | PASS (parsial) | combat berjalan di dalam simulasi gameplay; belum ada simulasi combat terpisah |
| 9 | Seluruh boss | PASS | Alfa, Kepala, Naga, Duskit dikalahkan bot; kegagalan dan kemenangan diuji |
| 10 | Seluruh ending | PASS (parsial) | 3 gagal + Bertahan + 5 ending jalur teramati di simulasi; Mandiri/Komunitas/6 jalur diuji unit. Ending jalur Langkah belum teramati di simulasi |
| 11 | Inventory | PASS | unit |
| 12 | Journal | PASS | unit + screenshot UI |
| 13 | Skill | **NOT IMPLEMENTED** | Tahap 5 |
| 14 | Quest | **NOT IMPLEMENTED** | Tahap 5 |
| 15 | Relationship | **NOT IMPLEMENTED** | Tahap 5 |
| 16 | Mining | **NOT IMPLEMENTED** | Tahap 5 |
| 17 | Regenerasi | **NOT IMPLEMENTED** | Tahap 5 (Kisah belum punya pemulihan pasca-combat) |
| 18 | Batas statistik | PASS | unit + invarian simulasi |
| 19 | Input ekstrem | PASS (parsial) | `parseAngka` (kosong, non-angka, overflow, spasi); input UI dibatasi menu |
| 20 | Infinite loop | PASS | batas 30.000 prompt/game, 0 terpicu oleh game |
| 21 | Softlock | PASS | idem |
| 22 | Memory safety | PASS | ASan + UBSan pada unit, simulasi, frontend |
| — | Title/menu/transisi/animasi/boss/audio/jurnal/inventori/ending **di raylib asli** | **NOT TESTED** | perlu dijalankan di Windows |

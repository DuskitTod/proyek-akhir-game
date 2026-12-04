# INTEGRATION_PLAN — SYNTAX ODYSSEY: THE FALLEN KNIGHT'S SAGA

Dokumen ini dibuat **sebelum** kode diubah (Tahap 2), berdasarkan audit nyata kedua sumber (Tahap 1).
Status tiap bagian diperbarui di `PROGRESS.md`.

## 1. Hasil audit

### Source A — Kisah di Tanah Perbatasan (fondasi, dipertahankan)
Game raylib 640×360, ±1.700 baris C. Logika **blocking** (`printf`/`bacaAngka`) berjalan di thread terpisah dan dijembatani ke UI
(`src/gfx/gfx_bridge.c`). 9 karakter ber-sprite, 11 background, 10 lagu, 27 SFX, boss Alfa/Kepala/Naga + **Duskit** (pamungkas).
Telah teruji paritas (kode lama ≡ asli V0.0.0.3 dengan `-DNO_DUSKIT`), ASan/UBSan bersih.

### Source B — V5.3 (sumber sistem)
Garis keturunan proyek yang **sama** tetapi jauh lebih kaya. ±3.300 baris C, 99 berkas. Mesin **non-blocking** (`opts[]` + `gamePilih(i)`)
dengan UI Win32 GDI (`book.c`, tidak pernah dijalankan pengembangnya: NOT TESTED).
Baseline kami jalankan sendiri: `make test` = **180 PASS / 0 FAIL / 4 NOT TESTED**; `./sim 300 hati` berjalan.

| Isi V5.3 | Ukuran / fakta terverifikasi |
|---|---|
| Registry aksi | 159 baris (batas 512), pohon induk→anak sedalam ≤6, sub-kejadian, pembuka Hari Acak |
| Jalur hidup | 6: Pedang, Akar, Kertas, Kantong, Langkah, Lentera (poin 0–99, tingkat 0–3 lewat flag milestone) |
| Flag | 29 flag cerita dalam bitfield 128; syarat `perluFlag/tolakFlag`, `beriFlag`, aksi `sekali`, cuaca |
| Journal | buffer dinamis 64 KB→1 MiB, cadangan 4 KB untuk ending, tak pernah memotong diam-diam |
| Item | `pakaiRamuan()` tervalidasi (stok hanya berkurang bila ada efek nyata), 5 ramuan, batas tas 99 |
| Validasi | `validasiPohon`, `validasiFlag`, aritmetika jenuh, `parseAngka` aman |
| Ending | 3 gagal + 3 umum + **6 bertema jalur** |
| Cuaca | 6 jenis, memengaruhi dadu |
| Combat | **sama jenisnya dengan Kisah** (Serang/Bicara/Amati/Kabur/Item), boss berbeda nama (Penjaga Perbatasan dst.) |
| **Tidak ada di V5.3** | Defend, Counter, Status Effect, Skill, Boss Phase, NPC Relationship, Quest, Mining, Skill Tree UI. *V5.3 sendiri menjadwalkan NPC/Quest untuk "V5.4".* |

## 2. Pemetaan sistem (wajib)

| Sistem V5.3 | Sistem Kisah | Tindakan Integrasi | Alasan / catatan |
|---|---|---|---|
| Player stats (superset: `jalur[]`, `flag[]`, 5 ramuan, cap tumpukan) | `Player` | **Adaptasi** (perluas struct, pertahankan nilai awal & rumus Kisah) | Field bersama bertipe sama. **Nilai awal V5.3 (50/50/10/10) TIDAK dipakai**: baseline Kisah (70/60/30/20) dipertahankan. |
| Jalur kehidupan (6) | Progression (belum ada) | **Integrasi** (`jalur.c` + perk per tingkat) | Perk: Pedang→damage, Akar→heal, Kertas→dadu, Kantong→harga, Langkah→kabur/cuaca, Lentera→karma. Tingkat 0 = efek 0 ⇒ perilaku Kisah tidak berubah sebelum pemain berinvestasi. |
| Action registry + parent/child + sub-event | `action.c` (6 aktivitas statis) | **Adaptasi** → modul `story.c` (adapter *blocking*) | Mesin V5.3 non-blocking tak bisa dipakai langsung di arsitektur Kisah. Data 159 baris dipindah apa adanya; mesinnya ditulis ulang sebagai loop blocking di atas `bacaAngka`, sehingga otomatis tampil di UI raylib lewat jembatan. |
| Aktivitas inti Kisah (6) | `action.c` | **Dipertahankan** | Hub memuat 6 aktivitas inti + kartu cerita dari registry. Satu sistem energi, satu sistem umur, satu dadu. |
| Journal | UI + story | **Integrasi** (`journal.c` + penampil di UI) | Log layar (48 baris, per-scene) tetap untuk adegan sekarang; journal = riwayat permanen sesi. Peran berbeda, bukan duplikat. |
| Flag | Story progression | **Integrasi** (+ `FLG_BOS4` Duskit) | `FLG_BOS1..3`→Alfa/Kepala/Naga. |
| Item (`pakaiRamuan` validasi) | Inventory (`player.c`) | **Integrasi** (diganti nama `itemPakai`) | Memperbaiki bug Kisah: ramuan terbuang saat stat penuh. Ramuan 3→5 jenis (+Penyegar, +Penenang). |
| Validasi parameter | Core game | **Integrasi** (`util.c`, `validasi.c`) | `tambahJenuh`, `parseAngka`, validator pohon. |
| Ending (+6 bertema jalur) | `ending.c` | **Adaptasi** | Ending 7–12 ≥ 4 ⇒ UI otomatis memperlakukan sebagai ending baik. |
| Outcome (dadu) | `outcome.c` | **Dipertahankan (Kisah)**, V5.3 tidak dipakai | Offset dadu berbeda (−20 vs −12); satu dadu saja, milik Kisah. Efek V5.3 dikalibrasi lewat simulasi. |
| Cuaca | (belum ada) | **Integrasi** | Memengaruhi bonus dadu aksi cerita. |
| Regenerasi pasca-combat (anti-eksploit) | `combat.c` | **Adaptasi** (Tahap 5) | Aturan V5.3: pulih ≤ damage yang diterima di combat itu; hanya saat menang; idempoten. |
| Boss V5.3 (3 boss) | Boss Kisah + Duskit | **Bertentangan → tidak diadopsi** | Identitas boss Kisah dipertahankan. Hanya *mekanisme* (flag, hadiah tunggal) yang diambil. |
| UI `book.c` (Win32 GDI) | `src/gfx/*` (raylib) | **Bertentangan → tidak diadopsi** | Hanya data/logika; semua tampilan lewat raylib. |
| Simulasi (`sim.c`) | Tests | **Integrasi** (bot via `tests/headless_frontend.c`) | |
| Automated tests (`test_v53.c`) | Tests | **Adaptasi** | Uji yang relevan dipindah ke modul hasil integrasi. |
| Defend / Counter / Status / Skill / Boss Phase | Combat | **Baru (bukan dari V5.3)** — Tahap 5 | Dibangun di `combat.c`, UI di `battle_ui.c`. |
| NPC Relationship / Quest / Mining / Ore | — | **Baru (bukan dari V5.3)** — Tahap 5 | |

## 3. Konflik yang diidentifikasi dan resolusinya
| # | Konflik | Resolusi |
|---|---|---|
| 1 | Tipe `Aksi` (struct lokal di `action.c`) vs `Aksi` (registry V5.3) | Registry V5.3 diganti nama `AksiCerita` |
| 2 | `enum BG_*` registry vs `BG_*` pada `gfx_ui.h` | Registry diganti nama `LATAR_*` |
| 3 | `pakaiRamuan` ada di keduanya (beda tanda tangan) | V5.3 → `itemPakai()`; `pakaiRamuan` Kisah memanggilnya |
| 4 | `UMUR_MIN_MENANG` didefinisikan di `player.h` (V5.3) dan `ending.h` (Kisah) | Satu definisi di `ending.h` |
| 5 | `game.h`: API mesin V5.3 vs `jalankanGame` Kisah | Mesin V5.3 **tidak** disalin; diganti `story.h` |
| 6 | `JUMLAH_RAMUAN` 3→5 memengaruhi toko, item combat, ikon HUD | Semua pemakai diperbarui; ikon dikaji ulang di Tahap 6 |
| 7 | `batasi()` statis di `player.c` vs `util.c` V5.3 | Satu definisi di `util.c` |
| 8 | Keseimbangan: stat awal & dadu V5.3 lebih keras | Baseline Kisah dipertahankan; ukur dengan simulasi |
| 9 | Dua pencatat teks (log layar vs journal) | Peran dipisah (lihat tabel di atas); `story.c` menulis ke keduanya lewat satu fungsi |

## 4. Prinsip teknis
1. **Aditif & dapat dimatikan.** Seluruh integrasi di bawah `#ifndef NO_V53`. Dengan `-DNO_V53 -DNO_DUSKIT` perilaku harus identik byte-per-byte dengan V0.0.0.3 (uji paritas yang sudah ada).
2. **Satu sistem per fungsi**: satu `Player`, satu dadu, satu energi, satu umur.
3. **Logika tidak bergantung rendering**; UI hanya menampilkan hasil. Frontend tak boleh memanggil `rand()`.
4. Semua perubahan angka keseimbangan harus **diukur** (simulasi), bukan ditebak.
5. Tidak ada klaim "berhasil" tanpa uji; status PASS / FAIL / NOT TESTED dilaporkan.

## 5. Tahapan kerja
| Tahap | Isi | Status |
|---|---|---|
| 1 Audit | baca & jalankan kedua sumber | **SELESAI** |
| 2 Desain | dokumen ini | **SELESAI** |
| 3 Backup | `backup/` + checksum | **SELESAI** |
| 4 Core Integration | Player, jalur, flag, journal, item, validasi, registry, engine cerita, ending bertema, rebrand | **SELESAI** (build 1.0.0-alpha.1) |
| 5 RPG Expansion | Defend/Counter/Status/Skill/Boss Phase, NPC, Quest, Mining & Ore, regenerasi, balancing | belum |
| 6 Graphical Integration | Journal, Status, Skill Tree, Inventory, Quest, NPC, Mining, Settings di raylib | **sebagian**: judul, HUD 5 ramuan, Jurnal selesai |
| 7 Testing | seluruh daftar uji (bagian 17 prompt) | berjalan sepanjang tahap |
| 8 Delivery | ZIP final, README, CHANGELOG, laporan | belum |

## 6. Risiko utama
- **Keseimbangan**: aksi V5.3 menambah poin/uang/stat; bisa membuat Kisah terlalu mudah atau sulit → simulasi sebelum/sesudah.
- **Ukuran pekerjaan**: Tahap 5–6 memuat 7 sistem baru + ±10 layar UI; dikerjakan bertahap dengan uji tiap tahap.
- **Menu panjang**: hub gabungan bisa memuat belasan opsi; panel menu memakai scroll, tata letak lebar direncanakan di Tahap 6.
- **Win32/raylib asli** belum pernah diuji di lingkungan pengembangan ini (tidak ada Windows/raylib) → NOT TESTED sampai Anda menjalankannya.

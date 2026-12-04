# PROGRESS — catatan untuk melanjutkan sesi berikutnya

Versi build: **1.0.0-alpha.1** (target rilis: 1.0.0 — Integrated Edition). Rencana lengkap: `INTEGRATION_PLAN.md`.

## Status tahap
| Tahap | Status | Catatan |
|---|---|---|
| 1 Audit | SELESAI | Kedua sumber dibaca; baseline V5.3 dijalankan (180 PASS / 0 FAIL / 4 NOT TESTED) |
| 2 Integration Design | SELESAI | `INTEGRATION_PLAN.md` |
| 3 Backup | SELESAI | `backup/` + `CHECKSUMS.txt` (SHA-256 kedua ZIP) |
| 4 Core Integration | **SELESAI (lihat daftar di bawah)** | |
| 5 RPG Expansion | **BELUM** | Defend, Counter, Status Effect, Skill, Boss Phase umum, NPC, Quest, Mining & Ore, regenerasi pasca-combat, balancing |
| 6 Graphical Integration | **SEBAGIAN** | Selesai: judul, HUD 5 ramuan, Jurnal. Belum: Status, Skill Tree, Inventory, Equipment, Quest Log, NPC, Mining, Ore, Settings, layout lebar untuk menu cerita |
| 7 Testing | berjalan | `make test` (lihat `docs/LAPORAN_PENGUJIAN.md`) |
| 8 Delivery | BELUM | ZIP final 1.0.0 setelah Tahap 5–6 |

## Yang sudah masuk di Tahap 4
Rebrand (judul, versi, prolog, window) · `Player` diperluas (jalur[6], flag[128 bit], 5 ramuan, batas tumpukan 99) ·
`jalur.c` (6 jalur, tingkat 0–3, perk) · `flags.h` (+`FLG_BOS4` Duskit) · `journal.c` (permanen, aman) ·
`item.c` (`itemPakai` tervalidasi; `pakaiRamuan` Kisah memakainya) · `validasi.c` (validator pohon & flag) ·
registry 159 aksi (`aksi*.c`) · **`story.c`** (adapter blocking: hub, simpul, sub-kejadian, cuaca, flag) ·
ending bertema jalur (7–12) · perk jalur (Pedang→damage, Akar→heal/pulih, Kertas→dadu, Kantong→harga, Langkah→kabur, Lentera→karma) ·
penampil Jurnal di UI (tombol J / menu Jeda) · `tests/` (unit 287 cek, simulasi 8 kebijakan, paritas, frontend vs stub).

## Titik sambung penting (jangan dirusak)
* Semua integrasi di bawah `#ifndef NO_V53`; `-DNO_V53 -DNO_DUSKIT` HARUS tetap identik dengan V0.0.0.3 (`MODE=orig python3 tests/run_parity.py`).
* Satu dadu (`tentukanOutcome`), satu energi, satu umur. Efek visual tidak boleh memanggil `rand()`.
* Aksi cerita dipanggil dari `action.c` (kartu "Menjalani kisah hari ini") dan `jalankanWaktuLuang` (kejadian acak). Pertarungan memakai `mulaiEncounter` Kisah.
* UI hanya membaca snapshot jembatan; logika tidak boleh bergantung rendering. Setiap aksi baru di combat = satu `gfx_event` (satu perhitungan damage).

## Rencana Tahap 5 (urutan disarankan)
1. **Regenerasi pasca-combat** (anti-eksploit: pulih ≤ damage diterima, hanya saat menang, idempoten) — `combat.c`.
2. **Defend / Counter / Status Effect / Skill** — modul baru `status_effect.c`, `skill.c`; Skill per jalur memakai tingkat jalur
   (`jalurTier`) dengan biaya + batas pakai per pertarungan; tambah event `GFX_EV_*` dan animasi/sfx di `battle_ui.c`.
   Menu combat kini 5 aksi → perlu 6–7 (UI tombol lebar atau submenu "Skill").
3. **Boss Phase umum** — generalisasi pola Duskit (`giliranDuskit`) menjadi tabel fase per boss (`boss.c`), tetap satu kali per fase.
4. **NPC Relationship + Quest** — `relationship.c`, `quest.c`; kaitkan ke flag dan registry (kondisi `perluFlag`), hadiah sekali saja.
5. **Mining & Ore** — `mining.c` (lokasi, level/proficiency, 10 jenis ore 5 rarity, risiko/energi, pengolahan, jual, quest).
6. **Balancing**: lihat catatan di `docs/HASIL_SIMULASI.md` (jalur Akar/Kertas lemah vs Duskit; Langkah sulit capai ending jalur).
7. Setelah tiap modul: perluas `tests/test_integrasi.c` + `tests/sim_gameplay.c`, jalankan `make test`.

## Catatan penting dari sesi ini
* Registry V5.3 berbahasa orang pertama ("Aku…"), inti Kisah orang kedua ("Kamu…"). Jurnal berperan sebagai catatan harian sehingga konsisten; teks layar bercampur. Konversi 159 baris belum dilakukan.
* Menu cerita masih tampil di panel menu sempit; pilihan panjang membungkus 2–3 baris (bisa digulir). Tahap 6: layout lebar.

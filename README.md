# SYNTAX ODYSSEY: THE FALLEN KNIGHT'S SAGA
*Every Choice Has a Consequence. Every Battle Writes a Story.*

Dark-fantasy pixel-art RPG (C + raylib). Fondasi: **Kisah di Tanah Perbatasan** (dunia, tokoh, boss, grafis, audio tetap utuh),
diperkaya sistem **V5.3** (jalur kehidupan, flag, pohon aksi, jurnal, inventory aman, ending bertema).
**Build ini: 1.0.0-alpha.1 (Tahap 4: Core Integration).** Target rilis 1.0.0 — Integrated Edition. Lihat `PROGRESS.md`.

## Isi game saat ini
- Siklus hidup umur 1→106; 3 Hari Aksi + 2 Hari Acak per tahun; combat turn-based; toko & pandai besi (equipment Lv0–3).
- Boss: **Alfa Serigala (16)**, **Kepala Bandit (46)**, **Naga Perbatasan (86)** dan boss pamungkas **Duskit the Fallen Knight (106)**
  (zirah hitam keunguan, Lubang Hitam, fase 2, musik dan kematian khusus).
- **Enam jalur kehidupan**: Pedang, Akar, Kertas, Kantong, Langkah, Lentera — tumbuh dari pilihan, memberi perk (damage, penyembuhan, dadu, harga, kabur, karma).
- **Pohon aksi (159 aksi)**: pilihan cerita berubah menurut umur, flag, jalur, cuaca; sub-kejadian; aksi sekali pakai; kejadian acak.
- **Jurnal Perjalanan** (tombol **J** atau menu Jeda): riwayat permanen sesi, scroll & halaman.
- 5 jenis ramuan, batas tas 99, pemakaian tervalidasi (tidak terbuang sia-sia).
- 6 ending bertema jalur + 3 ending gagal + 3 ending umum.
- Musik per suasana (10 lagu), 27 efek suara, animasi per karakter/boss, cahaya dinamis.

**Belum ada (Tahap 5–6)**: Defend/Counter, Status Effect, Skill, NPC Relationship, Quest, Mining & Ore, regenerasi pasca-combat, layar Skill/Inventory/Quest/NPC/Mining/Settings. Lihat `docs/LAPORAN_INTEGRASI.md`.

## Kontrol
Panah/WASD pilih · Enter/Z/Spasi konfirmasi & lewati teks · Esc/X kembali (di toko = Keluar; selain itu menu Jeda) ·
**J** Jurnal · **M** mute · **−/=** volume · F11 layar penuh.

## Build Windows (MinGW-w64 / w64devkit + raylib)
1. Pasang **w64devkit** dan raylib 5.x/6.x untuk MinGW-w64 (folder berisi `include/` dan `lib/libraylib.a`).
2. Buka terminal w64devkit, masuk ke folder proyek (path berspasi: pakai tanda kutip, drive C: berada di `~` bila profil Anda di C:).
3. `make RAYLIB="$HOME/jalan/ke/raylib"`  → `SyntaxOdyssey.exe`. Jalankan **dari folder proyek** agar `assets/` ketemu.
   - `make -B` setelah mengubah file `.h`. `make release` = tanpa jendela konsol. `make console` = versi konsol tanpa raylib.
   - Menonaktifkan integrasi (perilaku V0.0.0.3 murni): `make CFLAGS_EXTRA="-DNO_V53 -DNO_DUSKIT"`.
## Build Linux
`make RAYLIB=/usr/local` (butuh libraylib, libGL, X11). Kompatibilitas Linux dengan raylib asli **NOT TESTED**.

## Struktur
```
src/            game (action, combat, player, shop, ending, game, outcome, util, main) + modul V5.3:
                jalur, journal, item, validasi, aksi*.c (registry 159 aksi), flags.h, story.c (adapter mesin cerita), version.h
src/gfx/        jembatan I/O, render, ui, scene_ui, battle_ui, animation, fx, audio, journal_ui
assets/         sprites, backgrounds, fx, ui, audio/{music,sfx}, assets.cfg
tools/          generator pixel art & audio (Python)
tests/          unit, simulasi, paritas, stub raylib, run_all.sh
docs/           laporan integrasi, pengujian, bug, hasil simulasi
backup/         ZIP & salinan Source A dan B (+ checksum) — TIDAK ikut dikompilasi
original_V0.0.0.3/   kode asli untuk uji paritas
```
## Pengujian
`make test` menjalankan seluruh rangkaian (unit 287 cek, simulasi, paritas, frontend vs stub raylib, ASan/UBSan). Hasil ada di `docs/LAPORAN_PENGUJIAN.md`.
**Grafis raylib asli dan audio nyata belum diuji di lingkungan pengembangan** — mohon verifikasi di Windows.

## Dokumen
`INTEGRATION_PLAN.md` (rencana & pemetaan) · `PROGRESS.md` (lanjutan) · `CHANGELOG.md` · `docs/*` · `backup/README.md`.

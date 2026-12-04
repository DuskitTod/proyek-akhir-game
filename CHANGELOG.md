# CHANGELOG

## 1.0.0-alpha.1 — Integrated Edition (Tahap 4: Core Integration)
Proyek berganti nama menjadi **SYNTAX ODYSSEY: THE FALLEN KNIGHT'S SAGA** (folder/berkas sumber tidak diganti nama).
### Ditambahkan (dari V5.3, diadaptasi)
- Jalur kehidupan (Pedang, Akar, Kertas, Kantong, Langkah, Lentera) dengan poin 0–99, tingkat 0–3 dan perk nyata.
- 29 flag cerita (+ `FLG_BOS4` untuk Duskit) dalam bitfield; syarat/hadiah flag, aksi sekali pakai.
- Registry 159 aksi (pohon induk→anak, sub-kejadian, kejadian Hari Acak, cuaca) lewat adapter `story.c`.
- Journal permanen (buffer dinamis, tak memotong diam-diam) + penampil di UI (J / menu Jeda).
- Inventory aman: 5 jenis ramuan (+Penyegar, +Penenang), batas tumpukan 99, `itemPakai` (stok hanya berkurang bila efek nyata).
- Validator registry/flag, aritmetika jenuh, `parseAngka`.
- 6 ending bertema jalur (ending 7–12).
### Diubah
- Menu Hari Aksi: kartu "Menjalani kisah hari ini". Hari Acak: 50% pertemuan (asli) dipertahankan; sisanya kejadian cerita.
- Toko memakai harga efektif (diskon Kantong + Kawan Pasar) dan batas tas.
- Judul, tagline, versi, window caption, prolog.
- Mengganti `static batasi()` di player.c dengan `batasi()` di util.c; `acak()` aman untuk rentang terbalik (urutan RNG identik untuk rentang valid).
### Diperbaiki
- Ramuan tidak lagi terbuang saat stat penuh / buff sudah aktif (dari V5.3).
- Pembelian di toko tidak bisa melewati batas tas 99.
- Jembatan: baris teks sangat panjang dipatahkan di spasi, bukan memotong kata.
- Pointer `Player` tidak lagi dipegang jembatan setelah game selesai (ditemukan ASan, versi sebelumnya).
### Pengujian baru
- `tests/test_integrasi.c` (287 pengecekan, ASan+UBSan), `tests/sim_gameplay.c` (8 kebijakan bot × N game, deteksi softlock/invarian/cakupan),
  paritas dua mode (`orig` dan `full`), `tests/run_all.sh`.
### Belum (Tahap 5–6)
Defend, Counter, Status Effect, Skill, Boss Phase umum, NPC, Quest, Mining & Ore, regenerasi pasca-combat, UI Status/Skill/Inventory/Quest/NPC/Mining/Settings.

## Riwayat sebelumnya (Kisah di Tanah Perbatasan)
- Versi grafis raylib; boss Duskit the Fallen Knight (Black Hole, fase 2); musik & SFX; upgrade grafis (shading, cahaya, awan, hit-stop).
- V0.0.0.3: versi konsol asli (disimpan di `original_V0.0.0.3/`).

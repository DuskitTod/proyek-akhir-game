# Kisah di Tanah Perbatasan — Edisi Grafis (RPG 2D Pixel Art, Dark Fantasy)

Versi grafis dari proyek C **V0.0.0.3**, memakai **raylib**. Logika game asli (stat, combat, RNG, toko, ending)
**tidak diubah**; yang ditambahkan hanya lapisan presentasi.

## Yang baru di versi ini
- **Boss pamungkas: Duskit the Fallen Knight** (muncul tepat sebelum ending, di umur 106). Zirah hitam keunguan, tanduk panjang, pauldron berduri,
  jubah, pedang void. Pola: 3 serangan biasa lalu 1 **LUBANG HITAM** (2× kekuatan + Mental −6); di bawah 50% HP masuk **fase 2**
  (kekuatan +2, Lubang Hitam tiap giliran ke-3). HP 230, kekuatan 12. Kalah = ending gagal Kesehatan seperti biasa.
  Keseimbangan (simulasi Monte-Carlo dengan rumus combat asli, ±5000 percobaan): peralatan Lv0–1 hampir pasti kalah,
  Lv2 ≈ 20–60% menang, Lv3 ≈ 100% — yaitu *ujian persiapan*, bukan tembok. Angka bisa diubah di `combat.c` (`HP_BOSS`, `KEKUATAN_BOSS`).
- **Audio**: 10 lagu loop mulus per suasana (menu, desa, hutan, toko, pandai besi, pertarungan, boss, **boss pamungkas**, kemenangan, kekalahan)
  dan 27 efek suara (menu, ketikan, tebasan, cakar, api, ramuan, koin, tempa, kematian, raungan boss, lubang hitam, dll.). Lagu berganti dengan crossfade
  mengikuti scene. Semua disintesis sendiri (`tools/gen_audio.py`) — tanpa sampel pihak ketiga. Kontrol: **M** mute, **−/=** volume.
- **Upgrade grafis**: shading baru (bayangan dingin keunguan, rim-light hangat, outline selektif), semua sprite digambar ulang dan
  dipotong pas tanpa piksel menyentuh tepi frame; arena *void* dengan lubang hitam; cahaya dinamis berkedip (jendela, lentera, tungku, bulan);
  awan paralaks; color grading per area; panel/bar bergradasi dengan segmen; hit-stop & guncangan layar; transisi pita masuk pertarungan;
  animasi lubang hitam, kilau fase 2, dan kematian "tersedot" untuk Duskit.

## Status pengujian (jujur)
| Diuji | Cara | Hasil |
|---|---|---|
| Kode lama **tidak berubah** | `-DNO_DUSKIT` vs kode ASLI V0.0.0.3, seed & jawaban sama, transkrip dibandingkan byte-per-byte | **50/50 identik** (30 acak + 20 pemain waras) |
| Duskit & jembatan I/O | build konsol dari `src/` vs build jembatan thread, termasuk lompat langsung ke Duskit | **48/48 identik**; bot menang dgn gear Lv3, kalah dgn gear lemah |
| Frontend (render, animasi, UI, audio) | dikompilasi `-Wall -Wextra` (0 warning) dan **dijalankan** melawan stub raylib + bot, di bawah AddressSanitizer + UBSan, semua boss/ending/kematian/jeda | 0 error memori (15 run × 5 umur). Pernah menemukan 1 bug nyata (pointer menggantung) — sudah diperbaiki |
| Aset | generator memaksa tidak ada piksel menyentuh tepi frame; seam loop musik diukur | frame bersih; seam loop ≤ 1× selisih sampel normal (mulus) |
| Tata letak | screenshot dari stub (`tests/replay.py`) diperiksa manual | tidak ada teks/UI keluar layar |
| **Jendela raylib asli (grafik) & suara asli** | **BELUM diuji** (sandbox tanpa internet, tanpa raylib, tanpa speaker) | tolong verifikasi di mesin Anda; saya tidak bisa "mendengar" audio, hanya memverifikasi level, clipping, dan loop secara numerik |

Kemungkinan perlu penyetelan saat pertama jalan: loudness relatif lagu/SFX, lebar font bawaan raylib, dan kompatibilitas API audio raylib 6.x
(kode memakai `LoadSound/PlaySound/LoadMusicStream/UpdateMusicStream/SetMasterVolume` dan field `frameCount`). Jika kompilasi audio gagal, kirim pesannya.

## Persyaratan & build (Windows)
1. Compiler MinGW-w64 modern (disarankan **w64devkit**; GCC 4.9 Dev-C++ lama tidak cukup untuk raylib).
2. raylib 5.x untuk MinGW-w64: https://github.com/raysan5/raylib/releases (`raylib-5.x_win64_mingw-w64.zip`). Ekstrak ke `C:/raylib/raylib` (berisi `include/` dan `lib/libraylib.a`).
3. Di folder proyek: `make` (atau `make RAYLIB=D:/jalan/ke/raylib`). Hasil: `KisahTanahPerbatasan.exe`. Jalankan dari folder proyek (agar `assets/` ketemu).
   `make release` = tanpa jendela konsol. Perintah manual setara:
   `gcc -std=gnu99 -O2 -DGFX -Isrc -Isrc/gfx -IC:/raylib/raylib/include src/*.c src/gfx/*.c -o game.exe -LC:/raylib/raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -pthread`
4. `make console` membangun versi konsol tanpa raylib (perilaku sama dengan V0.0.0.3).

## Kontrol
Panah / WASD pilih · Enter / Z / Spasi konfirmasi & lewati teks · Esc / X kembali (di toko = Keluar; selain itu membuka Jeda) · F11 layar penuh · **M** mute · **−/=** volume. Satu tombol = satu aksi.

## Struktur
```
src/            kode game asli (action, combat, player, shop, ending, game, outcome, util, main) + hook kecil
src/gfx/        gfx_bridge.c (jembatan I/O thread)  render.c  ui.c  scene_ui.c  battle_ui.c  animation.c  fx.c  *.h
assets/         sprites/ (9 karakter), backgrounds/ (11), ui/, fx/, audio/{music,sfx}, assets.cfg, fonts/ (opsional)
src/gfx/audio.c musik crossfade + SFX (aman bila perangkat audio tidak ada)
tools/          gen_assets.py chars.py pixlib.py (pixel art)  gen_audio.py (musik & SFX; butuh numpy + ffmpeg)  — semua ORIGINAL
tests/          run_parity.py, headless_frontend.c, raylib_stub/, replay.py
original_V0.0.0.3/   salinan kode asli untuk uji paritas
```
Resolusi internal 640×360 → render-texture, filter *point*, skala bilangan bulat (letterbox, rasio 16:9 dijaga).

## Cara kerja integrasi
Game berjalan di **thread terpisah**; `printf/bacaAngka/tungguEnter/bersihkanLayar` dialihkan (`util.h`/`util.c`) ke `gfx_bridge.c`.
Daftar "N. teks" di akhir log otomatis jadi menu. Hook `gfx_event(...)` di `combat.c`/`player.c` hanya **memberi tahu** UI
(serangan, hit, mati, ramuan, kabur…); logika **menunggu** animasi selesai sehingga **satu aksi = satu perhitungan damage**
dan HP di layar berubah tepat saat pukulan mengenai. Frontend tidak pernah menyentuh state/RNG game
(efek visual memakai PRNG sendiri, tidak memakai `rand()`).

## Fungsi/berkas yang diubah di kode asli
- `util.h`: `#include "gfx.h"` (mengalihkan `printf` hanya di build `-DGFX`). `util.c`: 3 fungsi I/O punya versi GFX.
- `ending.c`: tambah `#include "util.h"`. `main.c`: titik masuk GFX (+ seed opsional `KP_SEED`).
- `game.c`: 6 hook scene/ending, teks prolog lebih kelam, dan `bossTerakhir()` (Duskit) — semuanya di dalam `#ifndef NO_DUSKIT`.
- `action.c`: toko/pandai besi dibungkus `gfx_push/pop`. `player.c`: 1 event ramuan.
- `combat.c`: hook event + data boss ke-4 dan `giliranDuskit()` (di dalam `#ifndef NO_DUSKIT`); rumus boss lama tidak berubah. Struct `Target` dapat 4 field, `nama` diperlebar ke 32.
- Build konsol: semua hook menjadi no-op (macro kosong).
- Tambahan UI: jeda "[Enter] Lanjut" di akhir tiap pertarungan agar hasil bisa dibaca (hanya di build GFX).

## Yang TIDAK ada (karena tidak ada di game asli)
Save/Load, Settings (selain mute/volume), nama karakter, sistem dialog bercabang/potret. Karena itu menu utama hanya: Permainan Baru, Kontrol, Keluar.

## Batasan yang diketahui
- Pixel art dibuat prosedural lewat skrip: konsisten & unik per karakter, tetapi bukan sekualitas seniman manusia. Semua sprite
  bisa diganti: timpa PNG di `assets/` dan sesuaikan `assets/assets.cfg` (ukuran frame, jumlah idle, gaya mati).
  Urutan frame sheet: idle×4, windup, strike, hurt; animasi mati dilakukan lewat kode.
- Font memakai font bitmap bawaan raylib. Untuk font pixel kustom (mis. lisensi OFL) taruh `assets/fonts/pixel.ttf`.
- Musik/SFX bergaya chiptune-atmosferik hasil sintesis; bukan komposisi studio. Ganti dengan file Anda sendiri di `assets/audio/` (nama file sama; musik OGG/WAV).
- Hook debug `KP_DEBUG_AGE` hanya aktif jika dikompilasi dengan `-DGFX_DEBUG` (bukan di build biasa).

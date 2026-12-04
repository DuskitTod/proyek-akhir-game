# Laporan Pengujian V5.3

Dijalankan dengan `make test` (gcc 13.3, `-fsanitize=address,undefined`, LeakSanitizer aktif).
Hasil: **PASS 180 | FAIL 0 | NOT TESTED 4**. Tambahan:
- `make sim-asan`: 1000 `hati` + 500 `acak` + 500 `belanja` + 500 `fuzz` (indeks tak valid), semuanya **0 macet**, tanpa galat sanitizer.
- `make test-konsol`: masukan kosong/huruf/negatif/angka raksasa/baris 300 karakter ditangani.
- Build `make all` dengan `-Wall -Wextra -Wpedantic -Wshadow -Wconversion`: 0 warning.

## Cakupan terhadap daftar permintaan (Bagian 2-G)
| Permintaan | Status |
|---|---|
| Input kosong / karakter / negatif / sangat besar | PASS |
| HP, energi, mental di 0 dan maksimum | PASS |
| Inventory kosong, item habis, item saat stat penuh | PASS |
| Stack mencapai batas | PASS |
| Journal mencapai kapasitas | PASS |
| Node tidak valid | PASS |
| Combat menang / kalah / kabur (+ damai, dirampok, batal) | PASS |
| Regenerasi setelah combat (sekali, terbatas, anti-eksploit) | PASS |
| Boss selesai & tak bisa dihindari | PASS |
| Seluruh 12 ending (3 gagal + Mandiri, Komunitas, Bertahan, 6 jalur) | PASS |
| Simulasi otomatis, softlock, infinite loop | PASS (300 acak + 300 fuzz di dalam tes; ribuan di sim) |
| `book.c` (Win32), build Windows, TTY interaktif, validator pada data rusak | **NOT TESTED** (alasan & cara uji di bawah) |

## NOT TESTED — cara menguji
1. **book.c**: di Windows dengan MinGW-w64 jalankan `build.bat`, buka `kisah.exe`, mainkan satu kehidupan, tekan PgUp/PgDn untuk membaca ulang. Jurnal kini `char*` (bukan array); `book.c` hanya memakai `jr.teks` dan `jr.panjang`, jadi seharusnya kompatibel.
2. **build.bat / Dev-C++**: `Project/*.dev` dan `Makefile.win` milik V5.2 tidak diperbarui (tidak ada `item.c`, `validasi.c`); gunakan `build.bat` atau tambahkan dua berkas itu ke proyek.
3. **TTY interaktif**: jalankan `./konsol` dan coba masukan buruk secara manual.
4. **Validator vs data rusak**: tabel aksi bertipe `const`; butuh tabel palsu terpisah.

## Keluaran lengkap
```
=== Uji otomatis Kisah di Tanah Perbatasan V5.3 ===

--- G1. Input: kosong, karakter, negatif, sangat besar ---
PASS  parse: string kosong ditolak
PASS  parse: hanya spasi/newline ditolak
PASS  parse: NULL ditolak
PASS  parse: huruf ditolak
PASS  parse: angka+huruf ditolak
PASS  parse: dua angka ditolak
PASS  parse: tanda saja ditolak
PASS  parse: negatif di luar rentang
PASS  parse: nol di luar rentang 1..5
PASS  parse: 6 di luar rentang 1..5
PASS  parse: angka raksasa (>long) ditolak
PASS  parse: INT_MAX+1 ditolak
PASS  parse: INT_MIN-1 ditolak
PASS  parse: *out tak berubah saat gagal
PASS  parse: '3\n' valid
PASS  parse: batas bawah 1 valid
PASS  parse: batas atas 5 valid

--- E. Validasi parameter util/player ---
PASS  acak(INT_MIN, INT_MAX) tanpa overflow/crash
PASS  acak dalam rentang
PASS  acak(5,3) = 5 (rentang terbalik aman)
PASS  batasi rentang terbalik aman
PASS  tambahJenuh(INT_MAX,1) = INT_MAX
PASS  tambahJenuh(INT_MIN,-1) = INT_MIN
PASS  salinTeks dst NULL aman
PASS  salinTeks kapasitas 0 aman
PASS  salinTeks memotong dengan NUL
PASS  tambahTeks tidak melewati kapasitas
PASS  tambahTeks dst NULL aman

--- G5-7. HP / Energi / Mental: 0 dan maksimum; integer overflow ---
PASS  ubahStat(+INT_MAX) dijepit ke STAT_MAX
PASS  ubahStat(INT_MIN) dijepit ke 0 (tanpa overflow)
PASS  ubahStat indeks tak valid diabaikan
PASS  pointer Player NULL tak crash
PASS  karma dijepit KARMA_MAX
PASS  karma dijepit KARMA_MIN
PASS  jalur dijepit JALUR_MAKS
PASS  tambahJalur indeks tak valid diabaikan
PASS  efekEq level rusak tak membaca di luar array (ASan)
PASS  efekEq indeks tak valid = 0
PASS  setFlag/punyaFlag di luar rentang aman
PASS  tambahRamuan dijepit RAMUAN_MAKS
PASS  tambahRamuan n negatif / indeks salah = 0
PASS  tambahBahan dijepit BAHAN_MAKS
PASS  HP 0 -> ending gagal kesehatan
PASS  HP maks -> tidak gagal
PASS  Mental 0 -> ending gagal mental
PASS  Emas 0 -> ending gagal miskin
PASS  energi 0: pakaiEnergi(1) gagal tanpa mengubah energi
PASS  energi maks: pakaiEnergi(1) berhasil
PASS  pakaiEnergi biaya negatif tak menambah energi

--- A. Konsumsi item ---
PASS  heal saat HP penuh ditolak (PAKAI_PENUH)
PASS  heal HP 90: pulih tepat 10, tidak melewati maks
PASS  heal dengan Akar tingkat 3: +35
PASS  segar saat energi penuh ditolak
PASS  segar kurang 1 energi: +1 saja (tak melewati maks)
PASS  segar energi 0: +2
PASS  segar di tengah combat ditolak (konteks)
PASS  tenang saat Mental penuh ditolak
PASS  tenang Mental 95: +5, tak melewati maks
PASS  tenang Mental 0: +20
PASS  kekuatan di luar combat ditolak, stok utuh
PASS  kekuatan di combat berhasil
PASS  kekuatan kedua saat buff aktif ditolak (tak bertumpuk)
PASS  keberuntungan pertama berhasil
PASS  keberuntungan kedua saat aktif ditolak

--- G8-9. Inventory kosong / item habis / negatif / game over ---
PASS  inventory kosong: ditolak (KEHABISAN)
PASS  stok negatif diperbaiki ke 0, tidak makin negatif
PASS  pemakaian setelah game over ditolak
PASS  indeks ramuan -1 / 99 / NULL ditolak
PASS  setiap penolakan punya pesan yang jelas

--- A. Konsumsi item lewat alur permainan (menu tas) ---
PASS  menu tas menampilkan ramuan penyembuh
PASS  menu: heal saat HP penuh -> tetap di tas, stok 2
PASS  menu: pesan penolakan tertulis di buku
PASS  menu: 200 penolakan identik tidak memenuhi buku
PASS  menu: penolakan tak memakai giliran/energi
PASS  menu: heal HP 50 berhasil (+20), stok 1, kembali ke hub
PASS  setelah game over, gamePilih tidak memproses apa pun

--- B. Stack, navigasi node, validasi pohon ---
PASS  node uji tersedia (id 30, 33)
PASS  masukNode saat stack penuh dibatalkan (return 0)
PASS  stack penuh: sp tak berubah & scene tak pindah
PASS  masukNode indeks -1 ditolak
PASS  masukNode indeks nall ditolak
PASS  masukNode indeks INT_MAX ditolak
PASS  masukNode indeks INT_MIN ditolak
PASS  masukNode tak valid: sp tetap 0, tercatat
PASS  bangunNode dengan sp=0 tidak crash & beri jalan keluar
PASS  bangunNode dengan sp negatif aman
PASS  bangunNode dengan stk[0] tak valid aman
PASS  keluarNode saat sp=0 tidak membuat sp negatif; kembali ke hub
PASS  mendorong node berulang tak pernah melewati MAXSTK
PASS  aksi dengan parent salah ditolak: tak ada perubahan keadaan
PASS  anak simpul dipilih dari hub ditolak
PASS  pilihAksi indeks tak valid tidak crash
PASS  validasi otomatis pohon aksi: 0 galat
      (Ringkasan pohon: 159 aksi, 0 galat, 19 peringatan.
)
PASS  jumlah aksi <= MAXAKSI (tak ada yang terpotong diam-diam)
PASS  audit flag: KAWAN_DESA/HUTAN/PASAR berstatus AKTIF
PASS  audit flag: tidak ada flag DIBACA-TAPI-TAK-PERNAH-DIBERI

--- D. Journal: kapasitas dan buffer ---
PASS  jurnalReset mengalokasikan buffer awal
PASS  tulis + sambung benar
PASS  paragraf baru dipisah dua newline
PASS  teks 5000 byte tidak terpotong (V5.2 memotong di 1024)
PASS  1000 tulisan ke buku kecil: panjang tak pernah >= batas, selalu NUL-terminated
PASS  buku penuh: penanda penuh menyala & byte ditolak dihitung
PASS  catatan 'buku penuh' ditulis tepat satu kali
PASS  tidak ada NUL di tengah teks (tak ada penulisan korup)
PASS  teks penting tetap tertulis memakai cadangan saat penuh
PASS  teks biasa ditolak utuh (tak ada potongan sebagian)
PASS  jurnalReset memulihkan keadaan penuh
PASS  pointer Journal NULL tidak crash
PASS  batas minimum dijepit (>=64)
PASS  batas maksimum dijepit JURNAL_MAKS
PASS  jurnalBebas melepas memori

--- D. Journal pada permainan penuh dengan batas kecil ---
PASS  permainan tetap selesai walau buku penuh
PASS  buku tidak pernah melewati batas
PASS  buku penuh terdeteksi & dilaporkan (penuh, terpotong>0)
PASS  teks ending tetap tertulis (cadangan)

--- F/G. Combat: menang, kalah, kabur, damai, batal + regenerasi terpusat ---
PASS  MENANG tanpa luka: combat selesai, hitung menang=1
PASS  MENANG tanpa luka: tidak ada pemulihan gratis (HP tetap)
PASS  MENANG dengan luka: pemulihan diberikan (>0)
PASS  pemulihan <= PULIH_BIASA_HP + Akar maks
PASS  pemulihan tak pernah menjadikan HP > HP awal combat (anti-farming)
PASS  selesaiCombat kedua kali tidak memberi pemulihan/hadiah ganda
PASS  opsi mengamati tersedia di combat
PASS  KALAH: combat berakhir tanpa hadiah/pemulihan
PASS  KALAH: ending gagal kesehatan, sebab = musuh biasa
PASS  KALAH: langkah lanjutan setelah tamat diabaikan
PASS  KABUR: berhasil dan combat selesai
PASS  KABUR: tidak ada pemulihan, tidak ada hadiah menang
PASS  DAMAI: selesai tanpa pemulihan
PASS  pedagang tersedia untuk uji
PASS  pedagang: pergi = KABUR tanpa pemulihan
PASS  pedagang dirampok: bukan kemenangan, tanpa pemulihan
PASS  BATAL: tanpa hadiah dan tanpa pemulihan
PASS  langkah combat setelah selesai (liar) diabaikan
PASS  buff kekuatan hilang setelah combat selesai

--- G. Boss selesai, boss tak bisa dihindari ---
PASS  boss: combat boss aktif, tier 0
PASS  boss: KABUR paksa ditolak, tak ada hadiah/flag
PASS  boss: bicara paksa ditolak, tak ada hadiah/flag
PASS  boss: opsi menu tak menyertakan bicara/kabur
PASS  boss kalah: flag BOS1 terpasang, reputasi +10, emas +10
PASS  boss kalah: Mental pulih +PULIH_BOSS_MENTAL
PASS  boss: hadiah tak bisa diklaim dua kali
PASS  startCombat(99) dijepit ke boss terakhir
PASS  startCombat(-7) menjadi encounter biasa
PASS  akhir tahun umur 16 memicu boss tier 0 (sekali)

--- F. Eksploitasi regenerasi: 400 combat berurutan ---
PASS  400 combat menang berturut-turut: HP tak pernah naik di atas HP awal combat

--- G. Seluruh kondisi ending ---
PASS  ending jalur Pedang dapat dicapai
PASS  ending jalur Akar dapat dicapai
PASS  ending jalur Kertas dapat dicapai
PASS  ending jalur Kantong dapat dicapai
PASS  ending jalur Langkah dapat dicapai
PASS  ending jalur Lentera dapat dicapai
PASS  ending Komunitas dapat dicapai
PASS  ending Mandiri dapat dicapai
PASS  ending Bertahan dapat dicapai
PASS  umur < 106: belum menang
PASS  akhiriGame menulis judul+teks untuk seluruh 12 ending dan menutup pilihan
PASS  alur nyata: Mental 0 setelah langkah -> ending gagal mental (sebab tekanan batin)
PASS  alur nyata: Emas 0 -> ending miskin

--- C. Flag pertemanan dan loot bahan ---
PASS  harga ramuan tanpa Kawan Pasar = dasar
PASS  Kawan Pasar: diskon 1 g
PASS  Kawan Pasar + Kantong 1: diskon bertumpuk, minimal 1 g
PASS  Kawan Desa: pemulihan akhir tahun +KAWAN_DESA_PULIH
PASS  membantu anak hilang (707) memberi FLG_KAWAN_DESA + pengumuman
PASS  melepas hewan terjerat (741) dapat memberi FLG_KAWAN_HUTAN
PASS  membantu gerobak pedagang (750) dapat memberi FLG_KAWAN_PASAR
PASS  loot L_BAHAN dipakai oleh aksi 34 (tidak lagi yatim)
PASS  jarahan L_BAHAN menambah 1-2 bahan nyata ke inventory
PASS  jarahan saat tas penuh: tidak melewati BAHAN_MAKS
PASS  beli ramuan saat tas penuh ditolak tanpa memotong emas

--- E/G. Parameter tidak valid ke API ---
PASS  gamePilih dengan indeks tak valid tidak mengubah keadaan/crash
PASS  pilihSp dengan kode tak dikenal/di luar rentang tidak crash (ASan)
PASS  pakai ramuan di luar scene tas diabaikan (tak crash)
PASS  kode pakai-ramuan di scene salah: stok & HP utuh
PASS  stepTempa indeks tak valid aman
PASS  stepToko indeks tak valid aman

--- G. Simulasi otomatis: tidak macet, tidak ada opsi kosong, tidak ada softlock ---
PASS  300 kehidupan acak: semuanya selesai (tak ada infinite loop)
PASS  300 kehidupan acak: opsi tak pernah kosong, sp selalu valid
PASS  300 kehidupan fuzz (indeks liar): semuanya selesai
PASS  300 kehidupan fuzz: opsi tak pernah kosong, sp selalu valid
PASS  hub tidak pernah kosong di semua rentang umur

--- NOT TESTED (di luar lingkungan uji ini) ---
NOT TESTED  book.c (jendela Win32 GDI): pagination, animasi, klik kartu -- butuh Windows + MinGW; uji manual: jalankan kisah.exe, mainkan 1 kehidupan, baca ulang dengan PgUp/PgDn
NOT TESTED  build.bat / Dev-C++ (SO.dev) dengan MinGW -- tidak ada Windows di lingkungan uji; bangun dengan build.bat dan laporkan galat bila ada
NOT TESTED  masukan keyboard interaktif pada terminal sungguhan -- konsol diuji lewat pipa (make test-konsol), bukan TTY interaktif
NOT TESTED  validator mendeteksi galat pada data rusak -- tabel aksi bertipe const; uji negatif butuh tabel palsu terpisah

==== RINGKASAN: PASS 180 | FAIL 0 | NOT TESTED 4 ====

```

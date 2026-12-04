# Laporan Bug V5.2 → V5.3 (sebelum / sesudah)

| # | Area | Bug di V5.2 | Bukti | Perbaikan V5.3 | Verifikasi |
|---|---|---|---|---|---|
| 1 | Item | `minum()` selalu `ramuan[i]--` walau HP/energi/mental penuh | bot menghabiskan ramuan penyembuh saat sehat (V5.2: 11k+ pemakaian sia-sia pada bot acak) | `item.c: pakaiRamuan()` memeriksa efek sebelum mengurangi stok | tes "heal saat HP penuh ditolak", "segar/tenang penuh", "buff aktif" |
| 2 | Item | stok bisa negatif / dipakai setelah tamat | audit kode | stok dijepit ≥0; param `gameOver` | tes stok negatif, game over |
| 3 | Stack | `masukNode()` saat `sp==MAXSTK` tidak mendorong tetapi tetap `scene=SC_NODE` → `stk[sp-1]` adalah parent salah | audit kode | mengembalikan 0, scene tak berubah, pesan, hitung `nodePenuhDitolak` | tes "stack penuh dibatalkan" |
| 4 | Stack | `bangunNode()` mengindeks `stk[sp-1]` tanpa cek `sp>0` | audit kode | guard + jalan keluar `SP_AMAN` | tes sp=0, sp<0, stk rusak |
| 5 | Navigasi | tak ada `keluarNode()`; `SP_KEMBALI` melakukan `sp--` mentah | audit kode | `keluarNode()` + `aksiSah()` cek parent/syarat/energi | tes parent salah, anak dari hub |
| 6 | Toko | `stepToko(k<0)` → `ramuan[-1]` | **UBSan**: `index -1 out of bounds for type 'int [5]'` | validasi rentang k | tes `stepToko(-1)` |
| 7 | Combat | boss dapat dibujuk/ditinggalkan lewat langkah paksa → hadiah boss tanpa menang | audit `endCombat` | guard boss + hadiah hanya `CB_MENANG` | tes "boss: kabur/bicara paksa ditolak" |
| 8 | Combat | hasil combat tersebar, tak idempoten | audit | `selesaiCombat()` satu pintu, `combatAktif` | tes klaim ganda |
| 9 | Regenerasi | tidak ada pemulihan pasca-combat sama sekali (hanya +10 HP/tahun) | audit | aturan terpusat (README), anti-eksploit | tes menang/kalah/kabur/damai/batal + 400 combat |
| 10 | Journal | `tambahBebas` membuang teks diam-diam saat penuh | audit | buffer dinamis, tolak utuh, penanda `penuh`, cadangan ending | tes kapasitas |
| 11 | Journal | `para/baris/sambung` memotong di 700 byte; `jurnalTulis` di 1024 | audit | format dinamis tanpa batas tetap | tes 5000 byte |
| 12 | Journal | spam penolakan ramuan memenuhi buku (ditemukan lewat simulasi: 961/1000 buku penuh pada bot) | simulasi | penolakan identik beruntun hanya ditulis sekali; gema kartu ditarik | tes "200 penolakan" |
| 13 | Input | `atoi()` pada angka raksasa (UB); sisa baris panjang bocor | audit | `parseAngka()` + pembuang sisa baris | tes parse, `make test-konsol` |
| 14 | Parameter | `ubahStat/ubahKarma/tambahJalur` rentan integer overflow; tak cek NULL; `efekEq` level rusak | audit | `tambahJenuh`, cek NULL, jepit level | tes ekstrem (ASan/UBSan) |
| 15 | Inventory | tumpukan ramuan/bahan tak terbatas | audit | batas 99, toko menolak tanpa memotong emas | tes tas penuh |
| 16 | Flag | `FLG_KAWAN_*` tak pernah diberikan; `L_BAHAN` tak dipakai | audit + sim V5.2 (`flag 23-25: 0`) | lihat tabel flag di README; `L_BAHAN` pada aksi 34 | tes + audit flag |
| 17 | Data | `nall` terpotong diam-diam bila aksi > MAXAKSI | audit | validator melaporkan; `MAXAKSI/MAXSTK` pindah ke `aksi.h` | tes validasi |

## Audit flag (dari `validasiFlag`, lengkap di `tests/laporan_flag.txt`)
- **AKTIF** (diberi + dibaca): `PEDANG/AKAR/KERTAS/KANTONG/LANGKAH/LENTERA 1-3`, `KAWAN_DESA/HUTAN/PASAR`, `LUKA_BERAT`, `TENAR` (dipakai sebagai syarat tabel).
- **Penanda progres** (diberi, belum dibaca): `HUTAN_MASUK`, `HUTAN_DALAM`, `BOS1-3`, `PENGEMBARA`. Sengaja **tidak dihapus**: ia adalah catatan progres cerita yang akan dibaca sistem Quest/NPC di V5.4. Tidak merusak apa pun.

## Hal yang bukan bug game tetapi ditemukan di bot uji
Bot lama memilih ramuan penyembuh tanpa memeriksa HP, dan bot belanja berputar di toko. Keduanya bug **bot** (`sim.c`), diperbaiki di sini.

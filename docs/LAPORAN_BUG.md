# LAPORAN BUG & KETERBATASAN (build 1.0.0-alpha.1)

## Bug yang ditemukan dan sudah diperbaiki selama integrasi
| # | Bug | Penyebab | Perbaikan | Ditemukan oleh |
|---|---|---|---|---|
| 1 | Header hari bergabung dengan "Cuaca hari ini…" | `printf` tanpa `\n` awal setelah header tanpa newline | `storyLaporHari` mencetak `\n` di awal | screenshot stub |
| 2 | Tombol J membuka lalu langsung menutup jurnal | `IsKeyPressed` dibaca dua kali dalam satu frame | dibaca sekali per frame | uji stub |
| 3 | Kata terpotong untuk paragraf cerita >199 karakter | jembatan memotong di batas buffer | patah di spasi terakhir | desain/uji |
| 4 | Pointer `Player` menggantung setelah game selesai | jembatan masih menyimpan pointer | `gfx_attach(NULL)` | ASan (sesi sebelumnya) |
| 5 | Jurnal kejadian acak tanpa kalimat pengantar "Aku akan…" | port kurang satu baris | ditambahkan | peninjauan jurnal di UI |
| 6 | Sprite lama menyentuh/terpotong tepi frame | padding kurang | frame dipotong pas, dijamin generator | generator (sesi sebelumnya) |

## Catatan: "bug" yang ternyata bug di bot uji (bukan di game)
Beberapa kali simulasi tampak softlock; semuanya berasal dari bot (mencoba membeli tanpa emas cukup, menempa tanpa bahan, berputar antara dua menu). Game menolak aksi itu dengan benar dan pemain sungguhan bebas memilih yang lain. Pendeteksi softlock tetap aktif (batas 30.000 prompt/game); hasil akhir: 0 softlock dalam 800 game.

## Keterbatasan yang diketahui (belum dibereskan)
1. **Suara naratif campur**: registry berbahasa orang pertama ("Aku…"), inti Kisah orang kedua ("Kamu…").
2. **Menu cerita sempit**: pilihan panjang membungkus 2–3 baris di panel menu; bisa digulir tetapi kurang nyaman. Perlu layout lebar (Tahap 6).
3. **Keseimbangan jalur**: dengan bot uji, jalur Akar dan Kertas belum pernah mengalahkan Duskit (0/50), Langkah 1/50; Lentera 9/50, Kantong 6/50, Pedang 5/50. Ending bertema Langkah belum tercapai bot. Kandidat penyetelan saat Skill ditambahkan.
4. Ending bertema jalur (≥36 poin) memiliki prioritas atas Mandiri/Komunitas; keduanya tetap terjangkau (diuji), tetapi jarang bila pemain banyak memilih jalur.
5. Cuaca hanya memengaruhi aksi cerita serta dadu kabur/negosiasi, bukan 6 aktivitas inti Kisah.
6. Cermin jurnal di UI menyimpan 96 KB terbaru (jurnal sendiri bisa sampai 1 MiB).
7. Kartu "kembali" di hub dapat dipilih berulang tanpa biaya (hanya melihat-lihat; mengacak ulang 4 kartu).
8. **Grafis raylib asli dan audio nyata belum diuji** (lihat laporan pengujian).

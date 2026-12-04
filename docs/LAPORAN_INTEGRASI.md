# LAPORAN INTEGRASI (build 1.0.0-alpha.1)

## A. Berhasil diintegrasikan
| Fitur | Bukti |
|---|---|
| Rebrand (judul, tagline, versi, window, prolog, README) | screenshot stub; `version.h` |
| Player diperluas (jalur, flag, 5 ramuan, batas) tanpa menghilangkan statistik Kisah | `test_integrasi` [player]; baseline Kisah 70/60/30/20 terjaga |
| Jalur kehidupan 6 + perk (Pedang→damage, Akar→heal/pulih tahunan, Kertas→dadu, Kantong→harga, Langkah→kabur, Lentera→karma) | kode `combat.c`, `story.c`, `player.c`, `shop.c`; simulasi menunjukkan tingkat jalur naik |
| Registry 159 aksi + hub + simpul + sub-kejadian + aksi sekali + syarat umur/energi/jalur/flag/cuaca | validator 0 galat; simulasi 142/159 aksi (89%) terjangkau |
| Kejadian Hari Acak berbasis registry (pertemuan asli 50% dipertahankan) | `action.c`; simulasi |
| Flag & boss: `FLG_BOS1..3` = Alfa/Kepala/Naga, `FLG_BOS4` = Duskit | `storyBossKalah`; simulasi mencatat |
| Journal permanen + penampil UI (scroll, halaman) | unit [journal]; screenshot stub |
| Inventory aman + validasi pemakaian item; 5 ramuan; batas tumpukan | unit [item], [player] |
| Ending 7–12 bertema jalur; ending asli tetap terjangkau | unit [ending]; simulasi |
| Cuaca (6 jenis) memengaruhi dadu aksi cerita dan dadu kabur/negosiasi | `story.c`, `combat.c` |
| Validator & aritmetika jenuh & `parseAngka` | unit [util], [validasi] |
| Boss, sprite, animasi, audio, grafis Kisah **utuh** | paritas `NO_V53+NO_DUSKIT` identik byte-per-byte dengan V0.0.0.3; frontend ASan bersih |

## B. Belum terintegrasi (dan alasannya)
| Fitur | Alasan |
|---|---|
| Defend, Counter, Status Effect, Skill, Boss Phase umum | **Tidak ada di V5.3** (V5.3 hanya punya Serang/Bicara/Amati/Kabur/Item). Fitur baru; dijadwalkan Tahap 5. |
| NPC Relationship, Quest, Mining & Ore | **Tidak ada di V5.3** (V5.3 sendiri menjadwalkannya untuk "V5.4"). Tahap 5. |
| Regenerasi pasca-combat dengan aturan anti-eksploit | Kisah belum punya pemulihan pasca-combat; dirancang bersama Tahap 5 (combat). |
| UI: Status, Skill Tree, Inventory, Equipment, Quest Log, NPC, Mining, Ore, Settings | Bergantung sistemnya (Tahap 5). Jurnal sudah ada. |
| Boss V5.3 (Penjaga Perbatasan dst.) | **Sengaja tidak diadopsi**: identitas boss Kisah dipertahankan. |
| UI Win32 `book.c`, mesin non-blocking `game.c`, `sim.c` V5.3, pasar/bengkel V5.3 | Bertentangan dengan arsitektur raylib/blocking Kisah; fungsinya sudah ada di Kisah (toko, pandai besi). |
| Nilai awal & dadu V5.3 | Baseline Kisah dipertahankan (satu dadu, satu keseimbangan). |
| Konversi teks registry ke orang kedua | Belum; jurnal berperan sebagai catatan harian. |

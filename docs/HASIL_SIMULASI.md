# HASIL SIMULASI (bot dalam-proses, 50 game per kebijakan, 8 kebijakan = 400 game per versi)

Bot: ACAK (uniform), CERITA (memilih kartu cerita, membeli bahan, menempa, minum ramuan), JALUR 0–5 (idem, tetapi condong ke satu jalur).
Mentah: `hasil/simulasi_v53_aktif.txt` dan `hasil/simulasi_baseline_no_v53.txt` (`-DNO_V53`, Duskit tetap ada).

| Kebijakan | Tamat V5.3 aktif | Duskit dikalahkan | Umur rata-rata | Tamat baseline Kisah | Umur rata-rata |
|---|---|---|---|---|---|
| ACAK | 0/50 | 0 | 11.0 | 0/50 | 14.1 |
| CERITA | **13/50** | 13 | 102.6 | 0/50 | 101.6 |
| JALUR Pedang | 5/50 | 5 | 101.0 | 0/50 | 98.4 |
| JALUR Akar | 0/50 | 0 | 90.8 | 0/50 | 103.4 |
| JALUR Kertas | 0/50 | 0 | 96.5 | 0/50 | 100.4 |
| JALUR Kantong | 6/50 | 6 | 100.8 | 0/50 | 104.6 |
| JALUR Langkah | 1/50 | 1 | 99.2 | 0/50 | 93.4 |
| JALUR Lentera | 9/50 | 9 | 99.7 | 0/50 | 93.2 |

## Temuan
* **Invarian**: 0 pelanggaran batas stat/ramuan/bahan/jalur/energi/karma/flag dalam 800 game. **0 softlock / infinite loop**.
* **Cakupan**: 142 dari 159 aksi registry (89%) dijalankan oleh bot.
* **Kesulitan**: bot dasar tidak bisa menamatkan baseline Kisah (0/400, semua gugur di sekitar Duskit, umur ±100). Dengan jalur/perk/cerita aktif, 34/400 bot menamatkan permainan. Duskit tetap sulit tetapi bisa dikalahkan: tujuan "ujian persiapan" terpenuhi tanpa melemahkan boss.
* **Boss**: bot yang memakai cerita mengalahkan Alfa dan Kepala di 84–98% game dan Naga di 60–92%; Duskit di 0–26%.
* **Jalur tidak seimbang** (perlu Tahap 5): Akar dan Kertas 0/50, Langkah 1/50 vs Lentera 9/50. Perk Akar/Kertas membantu bertahan hidup tetapi tidak menambah damage terhadap boss.
* Bot bukan pemain ahli; angka absolut hanya indikator relatif, bukan prediksi pemain manusia.

# Simulasi V5.2 vs V5.3 (1000 kehidupan per strategi, ASan+UBSan)

Bot identik, dikompilasi dari `sim.c` yang sama terhadap sumber V5.2 dan V5.3 (`docs/jalankan_sim_perbandingan.sh`).

| Strategi | Versi | Macet | Gagal | Tubuh | Miskin | Selesai umur 106 | Umur akhir rata² | Kes akhir |
|---|---|---|---|---|---|---|---|---|
| hati-hati | V5.2 | 0 | 754 | 651 | 103 | 246 | 83,5 | 23,8 |
| hati-hati | V5.3 | 0 | 703 | 586 | 117 | 297 | 86,4 | 33,2 |
| belanja+rakit | V5.2 | 0 | 138 | 0 | 138 | 862 | 99,7 | 83,2 |
| belanja+rakit | V5.3 | 0 | 129 | 0 | 129 | 871 | 99,9 | 93,0 |
| acak | V5.2 | 0 | 947 | 865 | 82 | 53 | 74,3 | 9,2 |
| acak | V5.3 | 0 | 811 | 700 | 111 | 189 | 83,7 | 22,8 |

**Penyebab kegagalan V5.3 (bot hati-hati)**: boss 586, kemiskinan 117, musuh biasa 0, aksi/kejadian 0, tekanan batin 0.
Damage rata-rata combat yang dimenangkan: musuh biasa 9,4 (bot hati-hati) / 5,6 (ber-perlengkapan); boss 67 / 46.

**Kesimpulan jujur**: perbaikan item + regenerasi mengurangi kematian, tetapi **boss tetap membunuh ±83% kegagalan**, dan Mental
hampir tak pernah menjadi ancaman. Ini bahan balancing V5.4 (boss, ekonomi, sumber damage Mental), tidak diubah di V5.3.
Bot-bot adalah heuristik sederhana, bukan pemain manusia; angka ini perbandingan relatif, bukan prediksi.

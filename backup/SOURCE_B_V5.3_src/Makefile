# Kisah di Tanah Perbatasan V5.3 - build Linux/macOS/MinGW untuk versi teks, simulasi, dan uji.
# Jendela Win32 (book.c): gunakan build.bat atau `make win` di MinGW.
CC      ?= gcc
WARN    = -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion -Wstrict-prototypes
STD     = -std=gnu99
SAN     = -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer
CORE    = game.c ending.c jalur.c journal.c outcome.c player.c util.c item.c validasi.c \
          aksi_registry.c aksi_umum.c aksi_pedang.c aksi_akar.c aksi_kertas.c aksi_kantong.c \
          aksi_langkah.c aksi_lentera.c aksi_acak.c

all: konsol sim

konsol: $(CORE) konsol.c
	$(CC) -O2 $(STD) $(WARN) $(CORE) konsol.c -o $@

sim: $(CORE) sim.c
	$(CC) -O2 $(STD) $(WARN) -DV53 $(CORE) sim.c -o $@

# Uji otomatis (white-box: tests/test_v53.c menyertakan game.c). Dengan ASan + UBSan.
test: tests/test_v53.c $(CORE)
	$(CC) -O1 -g $(STD) $(WARN) $(SAN) -DV53 -I. tests/test_v53.c $(filter-out game.c,$(CORE)) -o tests/test_v53
	./tests/test_v53

# Simulasi dengan sanitizer (deteksi buffer overflow/UB selama ribuan kehidupan)
sim-asan: $(CORE) sim.c
	$(CC) -O1 -g $(STD) $(WARN) $(SAN) -DV53 $(CORE) sim.c -o sim_asan
	./sim_asan 1000 hati && ./sim_asan 500 acak && ./sim_asan 500 belanja && ./sim_asan 500 fuzz

# Uji masukan konsol: kosong, huruf, negatif, angka raksasa, baris sangat panjang
test-konsol: konsol
	printf '\nabc\n-5\n0\n99999999999999999999\n1 2\n12abc\n$(shell head -c 300 /dev/zero | tr '\0' 'x')\nq\n' | ./konsol > /dev/null && echo "konsol: masukan buruk ditangani"

win:
	gcc -O2 -Wall -Wextra -std=gnu99 book.c $(CORE) -o kisah.exe -lgdi32 -mwindows

clean:
	rm -f konsol sim sim_asan tests/test_v53 *.o

.PHONY: all test sim-asan test-konsol win clean

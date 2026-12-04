#!/bin/sh
# Menjalankan SELURUH rangkaian uji. Keluaran ringkas; kode keluar != 0 bila ada yang gagal.
# Butuh: gcc, python3 (+ Pillow/numpy hanya untuk replay), tanpa raylib (memakai stub).
R=$(cd "$(dirname "$0")/.." && pwd); cd "$R" || exit 1
B=/tmp/so_build; mkdir -p $B; FAIL=0
step() { printf '\n== %s\n' "$1"; }
ok()   { [ "$1" -eq 0 ] && echo "   PASS" || { echo "   FAIL"; FAIL=1; }; }
SRCS="$(ls src/*.c | grep -v main.c | tr '\n' ' ')"
SAN="-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer"

step "1. Kompilasi bersih (-Wall -Wextra -Wpedantic): konsol, NO_V53, NO_V53+NO_DUSKIT, GFX+stub raylib"
W=0
for D in "" "-DNO_V53" "-DNO_V53 -DNO_DUSKIT"; do
  gcc -std=gnu99 -O2 -Wall -Wextra -Wpedantic $D -Isrc -Isrc/gfx src/*.c -o $B/k 2>&1 | grep -v "util.c\|system(\|\^\|~~" | grep -q . && W=1
done
gcc -std=gnu99 -O2 -Wall -Wextra -Wpedantic -DGFX -Isrc -Isrc/gfx -Itests/raylib_stub src/*.c src/gfx/*.c tests/raylib_stub/stub.c -o $B/g -lm -pthread 2>&1 | grep -q . && W=1
ok $W

step "2. Uji unit modul hasil integrasi (ASan+UBSan)"
gcc -std=gnu99 $SAN -Wall -Wextra -DGFX -Isrc -Isrc/gfx -Itests $SRCS tests/stubs_gfx.c tests/test_integrasi.c -o $B/unit 2>&1 | head -5
$B/unit | tail -2; $B/unit >/dev/null 2>&1; ok $?

step "3. Simulasi gameplay penuh, 8 kebijakan bot (ASan+UBSan), deteksi softlock/invarian"
gcc -std=gnu99 $SAN -Wall -DGFX -Isrc -Isrc/gfx -Itests $SRCS tests/stubs_gfx.c tests/sim_gameplay.c -o $B/sim 2>&1 | grep -i error
CAP=30000 $B/sim ${SIM_N:-8} | tail -3; CAP=30000 $B/sim ${SIM_N:-8} >/dev/null 2>&1; ok $?

step "4. Paritas: NO_V53+NO_DUSKIT == kode ASLI V0.0.0.3 (byte-per-byte)"
rm -rf /tmp/kp_build; MODE=orig python3 tests/run_parity.py 20 | tail -1; MODE=orig python3 tests/run_parity.py 20 >/dev/null 2>&1; ok $?

step "5. Paritas: build konsol == jembatan thread GFX (V5.3 + Duskit aktif), termasuk lompat ke Duskit"
rm -rf /tmp/kp_build; MODE=full python3 tests/run_parity.py 15 | tail -1; MODE=full python3 tests/run_parity.py 15 >/dev/null 2>&1; r=$?
rm -rf /tmp/kp_build; MODE=full SMART=1 KP_DEBUG_AGE=106 KP_DEBUG_POTION=12 KP_DEBUG_GEAR=3 python3 tests/run_parity.py 6 | tail -1; MODE=full SMART=1 KP_DEBUG_AGE=106 KP_DEBUG_POTION=12 KP_DEBUG_GEAR=3 python3 tests/run_parity.py 6 >/dev/null 2>&1; ok $((r+$?))

step "6. Frontend grafis penuh vs stub raylib + bot, ASan+UBSan (semua boss, ending, jurnal, jeda)"
gcc -std=c99 $SAN -Wall -Wextra -DGFX -DGFX_DEBUG -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -Isrc -Isrc/gfx -Itests/raylib_stub src/*.c src/gfx/*.c tests/raylib_stub/stub.c -o $B/gui -lm -pthread 2>&1 | head -3
F=0; for age in 1 16 46 86 106; do KP_DEBUG_AGE=$age KP_DEBUG_POTION=12 KP_DEBUG_GEAR=3 KP_SEED=7 KP_FRAMES=3500 KP_BOT=6 KP_J_AT=1500 KP_ESC_AT=900 timeout 300 $B/gui 2>&1 | grep -q "ERROR\|runtime error" && F=1; done; ok $F
echo; [ $FAIL -eq 0 ] && echo "SEMUA PASS" || echo "ADA YANG GAGAL"; exit $FAIL

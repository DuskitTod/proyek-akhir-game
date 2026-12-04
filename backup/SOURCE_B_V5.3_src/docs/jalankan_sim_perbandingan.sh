#!/bin/bash
# jalankan_sim.sh <label> <sumber-dir> <define> <strategi...> : sim dengan ASan+UBSan, 1000 kehidupan per strategi.
# sim.c disalin ke folder sementara agar #include "game.h" mengambil header dari <sumber-dir>, bukan dari V5.3.
SRC=$2; DEF=$3; OUT=/tmp/sim_$1; TMP=$(mktemp -d)
cp /home/claude/out/V5.3/sim.c $TMP/sim.c
FILES="game ending jalur journal outcome player util aksi_registry aksi_umum aksi_pedang aksi_akar aksi_kertas aksi_kantong aksi_langkah aksi_lentera aksi_acak"
[ -f $SRC/item.c ] && FILES="$FILES item validasi"
LIST=""; for f in $FILES; do LIST="$LIST $SRC/$f.c"; done
gcc -std=gnu99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined $DEF -I$SRC $LIST $TMP/sim.c -o $OUT 2>&1 | grep -E "error"
N=${RUNS:-1000}
for s in "${@:4}"; do echo "##### $1 strategi=$s"; $OUT $N $s 2>&1 | grep -v "^flag"; done

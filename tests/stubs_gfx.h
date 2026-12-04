#ifndef STUBS_GFX_H
#define STUBS_GFX_H
/* Pengganti jembatan/UI untuk uji dalam-proses: tidak ada thread, tidak ada raylib. */
#include <setjmp.h>
#include "player.h"
#define T_MAXOPT 32
typedef struct { int n; char teks[T_MAXOPT][240]; } MenuT;
typedef int (*PolicyFn)(const MenuT *m, int min, int max, void *ctx);
extern PolicyFn t_policy; extern void *t_ctx;
extern long t_prompts, t_prompt_cap; extern jmp_buf t_keluar; extern int t_keluar_aktif, t_softlock;
extern int t_ending; extern Player t_akhir; extern int t_ada_akhir;
extern int t_battle_event[16];
void t_reset(void);
const Player *t_pemain(void);
void t_cetak(int hidup);
#endif

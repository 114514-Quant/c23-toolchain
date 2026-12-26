// FEATURES: libc.threads.tss_create libc.threads.tss_delete libc.threads.tss_get libc.threads.tss_set libc.threads.TSS_DTOR_ITERATIONS
// C11 tss: per-thread values, destructor runs at thread exit.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <threads.h>
#include "aux/p2t.h"

static tss_t g_key;
static p2t_gate_t g_dtor;
static int g_dtor_val = -1;

static void dtor(void *p)
{
    g_dtor_val = (int)(intptr_t)p;
    tss_set(g_key, 0);          /* do not re-arm */
    p2t_gate_open(&g_dtor);
}

static int worker(void *arg)
{
    int me = (int)(intptr_t)arg;
    if (tss_get(g_key) != 0) return 1;
    if (tss_set(g_key, (void *)(intptr_t)(30 + me)) != thrd_success) return 2;
    if (tss_get(g_key) != (void *)(intptr_t)(30 + me)) return 3;
    return 0;                    /* exit: dtor runs with 30+me */
}

int main(void)
{
    if (tss_create(&g_key, dtor) != thrd_success) return 1;
    if (tss_get(g_key) != 0) return 2;

    thrd_t t[3];
    for (int i = 0; i < 3; i++) {
        if (thrd_create(&t[i], worker, (void *)(intptr_t)i) != thrd_success)
            return 3;
    }
    for (int i = 0; i < 3; i++) {
        int res = -1;
        if (thrd_join(t[i], &res) != thrd_success) return 4;
        if (res) return 5 + res;
    }
    if (g_dtor_val < 30 || g_dtor_val >= 33) return 6;  /* last dtor value */
    tss_delete(g_key);                   /* returns void */
    puts("OK tss");
    return 0;
}

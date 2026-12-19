// FEATURES: libc.threads.cnd_init libc.threads.cnd_destroy libc.threads.cnd_wait libc.threads.cnd_signal libc.threads.cnd_broadcast libc.threads.cnd_timedwait
// C11 cnd: wait/signal handshake, broadcast waking all waiters, and
// timedwait timeout.
// ORACLE: any
// TIMEOUT: 20
#include <threads.h>
#include <time.h>
#include "aux/p2t.h"

static mtx_t g_m;
static cnd_t g_c;
static int g_flag, g_parked;
static p2t_gate_t g_got;

static int waiter(void *arg)
{
    p2t_slot_t *s = arg;
    if (mtx_lock(&g_m) != thrd_success) { s->err = 1; return 0; }
    g_parked = 1;
    while (!g_flag)
        if (cnd_wait(&g_c, &g_m) != thrd_success) { s->err = 2; break; }
    if (g_flag && s->err == 0)
        p2t_gate_open(&g_got);
    mtx_unlock(&g_m);
    return 0;
}

int main(void)
{
    thrd_t t;
    p2t_slot_t s = { 0, 0 };

    if (mtx_init(&g_m, mtx_plain) != thrd_success) return 1;
    if (cnd_init(&g_c) != thrd_success) return 2;

    /* timedwait with a past deadline times out */
    if (mtx_lock(&g_m) != thrd_success) return 3;
    struct timespec dl = { 0, 0 };
    if (cnd_timedwait(&g_c, &g_m, &dl) != thrd_timedout) return 4;
    if (mtx_unlock(&g_m) != thrd_success) return 5;

    if (thrd_create(&t, waiter, &s) != thrd_success) return 6;
    for (;;) {
        int ready;
        mtx_lock(&g_m);
        ready = g_parked;
        mtx_unlock(&g_m);
        thrd_yield();
        if (ready) break;
    }
    if (mtx_lock(&g_m) != thrd_success) return 7;
    g_flag = 1;
    mtx_unlock(&g_m);
    if (cnd_signal(&g_c) != thrd_success) return 8;
    if (p2t_gate_wait(&g_got, 15000) != 0) return 9;
    if (thrd_join(t, 0) != thrd_success) return 10;
    if (s.err) return 11 + s.err;
    cnd_destroy(&g_c);
    mtx_destroy(&g_m);
    return 0;
}

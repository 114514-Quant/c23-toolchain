// FEATURES: libc.threads.mtx_init libc.threads.mtx_destroy libc.threads.mtx_lock libc.threads.mtx_trylock libc.threads.mtx_unlock libc.threads.mtx_timedlock
// C11 mtx: plain and recursive types, trylock, timedlock timeout and
// success, and mutual exclusion under threads.
// ORACLE: any
// TIMEOUT: 20
#include <threads.h>
#include <time.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 20000

static mtx_t g_m;
static long g_cnt;
static int g_err[N];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        if (mtx_lock(&g_m) != thrd_success) { s->err = 1; return 0; }
        g_cnt++;
        if (mtx_unlock(&g_m) != thrd_success) { s->err = 2; return 0; }
    }
    return 0;
}

int main(void)
{
    mtx_t m;
    if (mtx_init(&m, mtx_plain) != thrd_success) return 1;
    if (mtx_trylock(&m) != thrd_success) return 2;      /* free: succeeds */
    if (mtx_trylock(&m) != thrd_busy) return 3;         /* held by self */
    if (mtx_unlock(&m) != thrd_success) return 4;
    if (mtx_unlock(&m) != thrd_success) return 5;
    mtx_destroy(&m);

    /* recursive: same-thread relock works */
    if (mtx_init(&m, mtx_recursive) != thrd_success) return 6;
    if (mtx_lock(&m) != thrd_success) return 7;
    if (mtx_lock(&m) != thrd_success) return 8;
    if (mtx_unlock(&m) != thrd_success) return 9;
    if (mtx_unlock(&m) != thrd_success) return 10;
    mtx_destroy(&m);

    /* timed: timeout on a held mutex, success after release */
    if (mtx_init(&g_m, mtx_timed) != thrd_success) return 11;
    if (mtx_lock(&g_m) != thrd_success) return 12;
    struct timespec dl;
    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec += 20 * 1000000;
    if (dl.tv_nsec >= 1000000000) { dl.tv_nsec -= 1000000000; dl.tv_sec += 1; }
    if (mtx_timedlock(&g_m, &dl) != thrd_timedout) return 13;
    if (mtx_unlock(&g_m) != thrd_success) return 14;
    if (mtx_lock(&g_m) != thrd_success) return 15;
    if (mtx_unlock(&g_m) != thrd_success) return 16;

    /* contention */
    thrd_t t[N];
    p2t_slot_t slots[N] = {0};
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (g_cnt != (long)N * LOOPS) return 17;
    mtx_destroy(&g_m);
    return 0;
}

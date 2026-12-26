// FEATURES: libc.pthread.pthread_mutex_timedlock libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// pthread_mutex_timedwait on a mutex held by another thread times out with
// ETIMEDOUT, and succeeds once the holder releases it.
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include "aux/p2t.h"

static pthread_mutex_t g_m;
static p2t_gate_t g_locked, g_timedout, g_released;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;

    if (p2t_gate_wait(&g_locked, 15000) != 0) { s->err = 1; return 0; }
    struct timespec dl = p2t_deadline_ms(10);
    if (pthread_mutex_timedlock(&g_m, &dl) != ETIMEDOUT) {
        s->err = 2;                          /* holder still owns it */
        return 0;
    }
    p2t_gate_open(&g_timedout);
    if (p2t_gate_wait(&g_released, 15000) != 0) { s->err = 3; return 0; }
    dl = p2t_deadline_ms(5000);
    if (pthread_mutex_timedlock(&g_m, &dl) != 0) {
        s->err = 4;                          /* released, must succeed */
        return 0;
    }
    if (pthread_mutex_unlock(&g_m) != 0) s->err = 5;
    return 0;
}

int main(void)
{
    pthread_t t;
    p2t_slot_t s = { 0, 0 };

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (p2t_gate_init(&g_locked) != 0) return 2;
    if (p2t_gate_init(&g_timedout) != 0) return 3;
    if (p2t_gate_init(&g_released) != 0) return 4;

    if (pthread_mutex_lock(&g_m) != 0) return 5;
    if (pthread_create(&t, 0, worker, &s) != 0) return 6;
    p2t_gate_open(&g_locked);                /* worker may start timing out */
    if (p2t_gate_wait(&g_timedout, 15000) != 0) return 7;
    if (pthread_mutex_unlock(&g_m) != 0) return 8;
    p2t_gate_open(&g_released);
    if (pthread_join(t, 0) != 0) return 9;
    if (s.err != 0) return 10 + s.err;
    return 0;
}

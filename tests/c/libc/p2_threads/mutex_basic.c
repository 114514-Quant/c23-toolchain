// FEATURES: libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_destroy libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_unlock libc.pthread.PTHREAD_MUTEX_INITIALIZER
// Basic mutex lifecycle: init/lock/trylock/unlock/destroy, the static
// initializer, and EBUSY from trylock on a mutex held by another thread.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>
#include "aux/p2t.h"

static pthread_mutex_t g_m;
static p2t_gate_t g_locked, g_done;

static void *hold_worker(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
    p2t_gate_open(&g_locked);
    if (p2t_gate_wait(&g_done, 15000) != 0) { s->err = 2; return 0; }
    if (pthread_mutex_unlock(&g_m) != 0) s->err = 3;
    return 0;
}

int main(void)
{
    pthread_mutex_t m;

    if (pthread_mutex_init(&m, 0) != 0) return 1;
    if (pthread_mutex_trylock(&m) != 0) return 2;
    if (pthread_mutex_trylock(&m) != EBUSY) return 3;   /* already held by self */
    if (pthread_mutex_unlock(&m) != 0) return 4;
    if (pthread_mutex_lock(&m) != 0) return 5;
    if (pthread_mutex_unlock(&m) != 0) return 6;
    if (pthread_mutex_destroy(&m) != 0) return 7;

    static pthread_mutex_t m2 = PTHREAD_MUTEX_INITIALIZER;
    if (pthread_mutex_lock(&m2) != 0) return 8;
    if (pthread_mutex_unlock(&m2) != 0) return 9;
    if (pthread_mutex_destroy(&m2) != 0) return 10;

    /* trylock on a mutex held by another thread fails with EBUSY */
    pthread_t t;
    p2t_slot_t s = { 0, 0 };
    if (pthread_mutex_init(&g_m, 0) != 0) return 11;
    if (p2t_gate_init(&g_locked) != 0) return 12;
    if (p2t_gate_init(&g_done) != 0) return 13;
    if (pthread_create(&t, 0, hold_worker, &s) != 0) return 14;
    if (p2t_gate_wait(&g_locked, 15000) != 0) return 15;
    if (pthread_mutex_trylock(&g_m) != EBUSY) return 16;
    p2t_gate_open(&g_done);
    if (pthread_join(t, 0) != 0) return 17;
    if (s.err != 0) return 18 + s.err;
    if (pthread_mutex_destroy(&g_m) != 0) return 19;
    return 0;
}

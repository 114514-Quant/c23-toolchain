// FEATURES: libc.pthread.pthread_mutexattr_init libc.pthread.pthread_mutexattr_destroy libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutexattr_gettype libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_trylock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_mutex_destroy libc.pthread.PTHREAD_MUTEX_RECURSIVE
// A recursive mutex can be locked repeatedly by its owner and needs one
// unlock per lock; trylock by the owner succeeds.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <pthread.h>
#include "aux/p2t.h"

#define N 4

static pthread_mutex_t g_m;
static long g_cnt;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < 1000; k++) {
        if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
        if (pthread_mutex_lock(&g_m) != 0) { s->err = 2; return 0; }   /* depth 2 */
        g_cnt++;
        if (pthread_mutex_unlock(&g_m) != 0) { s->err = 3; return 0; }
        if (pthread_mutex_unlock(&g_m) != 0) { s->err = 4; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_mutexattr_t ma;
    int ty = -1;

    if (pthread_mutexattr_init(&ma) != 0) return 1;
    if (pthread_mutexattr_settype(&ma, PTHREAD_MUTEX_RECURSIVE) != 0) return 2;
    if (pthread_mutexattr_gettype(&ma, &ty) != 0 || ty != PTHREAD_MUTEX_RECURSIVE) return 3;
    if (pthread_mutex_init(&g_m, &ma) != 0) return 4;

    /* same-thread relock: three plain locks plus one trylock, then four unlocks */
    if (pthread_mutex_lock(&g_m) != 0) return 5;
    if (pthread_mutex_lock(&g_m) != 0) return 6;
    if (pthread_mutex_lock(&g_m) != 0) return 7;
    if (pthread_mutex_trylock(&g_m) != 0) return 8;
    for (int i = 0; i < 3; i++)
        if (pthread_mutex_unlock(&g_m) != 0) return 9;
    if (pthread_mutex_unlock(&g_m) != 0) return 10;
    if (pthread_mutex_trylock(&g_m) != 0) return 11;
    if (pthread_mutex_unlock(&g_m) != 0) return 12;

    pthread_t t[N];
    p2t_slot_t slots[N] = {0};
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (g_cnt != (long)N * 1000) return 13;

    if (pthread_mutex_destroy(&g_m) != 0) return 14;
    if (pthread_mutexattr_destroy(&ma) != 0) return 15;
    return 0;
}

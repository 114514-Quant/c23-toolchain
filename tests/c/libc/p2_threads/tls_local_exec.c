// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_broadcast
// thread_local storage: each thread gets its own initialized instance,
// mutations are thread-private, and the address differs across threads.
// CFLAGS: -ftls-model=local-exec
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

static thread_local int g_tls = 7;
static thread_local long g_tls_counts[4];
static _Atomic int g_ready;

#define N 4
#define LOOPS 300

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    if (g_tls != 7) { s->err = 1; return 0; }        /* initializer ran */
    int *self = &g_tls;
    g_tls = 100 + s->idx;
    for (int k = 0; k < LOOPS; k++) {
        g_tls_counts[s->idx]++;
        g_tls++;
    }
    if (g_tls != 100 + s->idx + LOOPS) { s->err = 2; return 0; }
    if (g_tls_counts[s->idx] != LOOPS) { s->err = 3; return 0; }
    if (self != &g_tls) { s->err = 4; return 0; }
    atomic_fetch_add(&g_ready, 1);
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (g_tls != 7) return 1;                        /* main's own instance */
    g_tls = 5;
    if (p2t_spawn(t, worker, slots, N) != 0) return 2;
    if (p2t_join(t, slots, N) != 0) return 3;
    if (g_ready != N) return 4;
    if (g_tls != 5) return 5;                        /* main's value intact */
    return 0;
}

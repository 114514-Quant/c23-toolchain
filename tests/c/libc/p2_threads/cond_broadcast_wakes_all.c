// FEATURES: libc.pthread.pthread_cond_broadcast libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// pthread_cond_broadcast wakes every parked waiter; each waiter re-checks its
// own predicate under the mutex before leaving the wait loop.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <sched.h>
#include "aux/p2t.h"

#define N 6

static pthread_mutex_t g_m;
static pthread_cond_t g_c;
static int g_parked, g_go, g_woke[N];

static void *waiter(void *arg)
{
    p2t_slot_t *s = arg;
    if (pthread_mutex_lock(&g_m) != 0) { s->err = 1; return 0; }
    g_parked++;
    while (!g_go)
        if (pthread_cond_wait(&g_c, &g_m) != 0) { s->err = 2; break; }
    if (g_go)
        g_woke[s->idx] = 1;
    g_parked--;
    pthread_mutex_unlock(&g_m);
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (pthread_mutex_init(&g_m, 0) != 0) return 1;
    if (pthread_cond_init(&g_c, 0) != 0) return 2;
    for (int i = 0; i < N; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, waiter, &slots[i]) != 0)
            return 3;
    /* wait until all N are parked inside cond_wait */
    for (;;) {
        int ok;
        pthread_mutex_lock(&g_m);
        ok = g_parked == N;
        pthread_mutex_unlock(&g_m);
        if (ok) break;
        sched_yield();
    }
    pthread_mutex_lock(&g_m);
    g_go = 1;
    pthread_mutex_unlock(&g_m);
    if (pthread_cond_broadcast(&g_c) != 0) return 4;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 5;
    for (int i = 0; i < N; i++)
        if (!g_woke[i]) return 6;
    return 0;
}

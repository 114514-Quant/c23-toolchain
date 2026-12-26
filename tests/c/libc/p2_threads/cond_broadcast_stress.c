// FEATURES: libc.pthread.pthread_cond_broadcast libc.pthread.pthread_cond_wait libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// Broadcast stress: 5 children run 10 rounds; main releases each round with
// one broadcast once every child is parked again.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include "aux/p2t.h"

#define N 5
#define ROUNDS 10

static p2t_rounds_t g_r;
static long g_done[N];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int r = 1; r <= ROUNDS; r++) {
        p2t_rounds_wait(&g_r, r);
        g_done[s->idx]++;
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (p2t_rounds_init(&g_r) != 0) return 1;
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0) {
        for (int r = 1; r <= ROUNDS; r++)
            p2t_rounds_release(&g_r, N, r);
        rc = p2t_join(t, slots, N);
    }
    if (rc != 0) return rc;
    for (int i = 0; i < N; i++)
        if (g_done[i] != ROUNDS) return 2;
    return 0;
}

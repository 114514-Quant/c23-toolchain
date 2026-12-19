/* Barrier phase consistency: after each round every thread observes that all
 * threads finished that round before any thread starts the next one. */
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait libc.pthread.pthread_barrier_destroy
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <pthread.h>
#include "aux/p2t.h"

#define N 4
#define ROUNDS 20

static pthread_barrier_t g_bar;
static long g_val[N];
static long g_seen[N][ROUNDS];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int r = 0; r < ROUNDS; r++) {
        g_val[s->idx] = r;
        pthread_barrier_wait(&g_bar);        /* all wrote r */
        long m = 0;
        for (int j = 0; j < N; j++)
            if (g_val[j] >= r)
                m |= (long)1 << j;
        g_seen[s->idx][r] = m;
        pthread_barrier_wait(&g_bar);        /* all observed before r+1 */
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    if (pthread_barrier_init(&g_bar, 0, N) != 0) return 1;
    for (int i = 0; i < N; i++) {
        slots[i].idx = i;
        slots[i].err = 0;
    }
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, worker, &slots[i]) != 0)
            return 2;
    for (int i = 0; i < N; i++)
        pthread_join(t[i], 0);
    for (int i = 0; i < N; i++)
        for (int r = 0; r < ROUNDS; r++)
            if (g_seen[i][r] != ((long)1 << N) - 1) return 3;
    pthread_barrier_destroy(&g_bar);
    return 0;
}

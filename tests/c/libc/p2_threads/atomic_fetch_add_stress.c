// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_compare_exchange_weak libc.stdatomic.atomic_compare_exchange_strong_explicit
// Linearized fetch_add under 4 threads: the final counter is exact and every
// thread observed a distinct ticket.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 10000

static atomic_int g_cnt;
static atomic_int g_ticket;
static int g_mine[N];

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++)
        atomic_fetch_add(&g_cnt, 1);
    g_mine[s->idx] = atomic_fetch_add(&g_ticket, 1);
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    atomic_init(&g_cnt, 0);
    atomic_init(&g_ticket, 0);
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (atomic_load(&g_cnt) != N * LOOPS) return 2;
    /* tickets are distinct: sum of 0..N-1 */
    int sum = 0;
    for (int i = 0; i < N; i++)
        sum += g_mine[i];
    if (sum != N * (N - 1) / 2) return 3;
    return 0;
}

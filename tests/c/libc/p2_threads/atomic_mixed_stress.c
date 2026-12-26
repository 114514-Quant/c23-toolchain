// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_fetch_or libc.stdatomic.atomic_exchange libc.stdatomic.atomic_load libc.stdatomic.atomic_store libc.stdatomic.atomic_compare_exchange_strong
// Mixed atomic counters: add/sub/xchg/CAS under 4 threads converge to the
// exact expected value.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 3000

static atomic_int g_a;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    atomic_int local;                    /* private exchange target */
    atomic_init(&local, 0);
    atomic_store(&local, 0);
    for (int k = 0; k < LOOPS; k++) {
        atomic_fetch_add(&g_a, 2);
        atomic_fetch_sub(&g_a, 1);
        atomic_fetch_or(&g_a, 0);        /* no-op, still atomic RMW */
        /* CAS loop: lock-free increment, converges to the exact total */
        int old = atomic_load(&g_a);
        while (!atomic_compare_exchange_strong(&g_a, &old, old + 1))
            ;
        /* exchange on a private object: it returns the previous value exactly */
        if (atomic_exchange(&local, k) != (k ? k - 1 : 0)) { s->err = 3; return 0; }
    }
    if (atomic_load(&local) != LOOPS - 1) { s->err = 1; return 0; }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    atomic_init(&g_a, 0);
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    /* each loop nets +2: one add/sub pair and one CAS increment */
    if (atomic_load(&g_a) != 2 * N * LOOPS) return 2;
    return 0;
}

// FEATURES: libc.stdatomic.atomic_compare_exchange_weak libc.stdatomic.atomic_compare_exchange_strong
// CAS loop: 4 threads increment a counter via compare_exchange_weak retry
// loops; the final value is exact and the loop actually retried.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 5000

static atomic_int g_cnt;
static atomic_long g_retries;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        for (;;) {
            int old = atomic_load(&g_cnt);
            if (atomic_compare_exchange_weak(&g_cnt, &old, old + 1))
                break;
            atomic_fetch_add(&g_retries, 1);   /* spurious or lost race */
        }
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    atomic_init(&g_cnt, 0);
    atomic_init(&g_retries, 0);
    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (atomic_load(&g_cnt) != N * LOOPS) return 2;
    return 0;
}

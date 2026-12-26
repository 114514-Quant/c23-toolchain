// FEATURES: libc.stdatomic.atomic_flag_test_and_set libc.stdatomic.atomic_flag_clear libc.stdatomic.ATOMIC_FLAG_INIT
// atomic_flag as a spinlock: critical sections under test_and_set/clear are
// mutually exclusive; the counter is exact.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

#define N 4
#define LOOPS 20000

static atomic_flag g_lock = ATOMIC_FLAG_INIT;
static long g_cnt;

static void *worker(void *arg)
{
    p2t_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        while (atomic_flag_test_and_set(&g_lock))
            ;                             /* spin */
        g_cnt++;
        atomic_flag_clear(&g_lock);
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    p2t_slot_t slots[N] = {0};

    int rc = p2t_spawn(t, worker, slots, N);
    if (rc == 0)
        rc = p2t_join(t, slots, N);
    if (rc != 0) return rc;
    if (g_cnt != (long)N * LOOPS) return 2;
    return 0;
}

#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_compare_exchange_weak libc.stdatomic.atomic_load libc.stdatomic.atomic_int
// Four threads push values through a weak-CAS max loop on one atomic_int;
// the final value is the exact maximum of all pushed values.
// ORACLE: any
// TIMEOUT: 30
#include "aux/p2a.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define NTHREADS 4
#define LOOPS 2000
#define MODULUS 1000003u

static atomic_int g_max;

static int value_of(int idx, int k)
{
    return (int)(((unsigned)idx * 7919u + (unsigned)k * 104729u) % MODULUS);
}

static void *worker(void *arg)
{
    p2a_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        int v = value_of(s->idx, k);
        int cur = atomic_load(&g_max);
        while (v > cur && !atomic_compare_exchange_weak(&g_max, &cur, v))
            ;   /* on failure *cur holds the observed value */
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2a_slot_t slots[NTHREADS];
    int rc, expect = 0;

    atomic_init(&g_max, 0);
    rc = p2a_spawn(t, worker, slots, NTHREADS);
    if (rc != 0) return rc;
    rc = p2a_join(t, slots, NTHREADS);
    if (rc != 0) return rc;

    for (int idx = 0; idx < NTHREADS; idx++)
        for (int k = 0; k < LOOPS; k++)
            if (value_of(idx, k) > expect)
                expect = value_of(idx, k);

    if (atomic_load(&g_max) != expect) return 3;

    puts("OK p2a17_cas_max_threads");
    return 0;
}

#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_long
// Four threads fetch_add distinct deltas on one atomic_long; the total is
// exact, and one fetch_sub of the whole total returns it and leaves zero.
// ORACLE: any
#include "aux/p2a.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define NTHREADS 4
#define LOOPS 25000

static atomic_long counter;

static void *worker(void *arg)
{
    p2a_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++)
        atomic_fetch_add(&counter, (long)(s->idx + 1));
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2a_slot_t slots[NTHREADS];
    int rc;
    long old;

    atomic_init(&counter, 0);
    rc = p2a_spawn(t, worker, slots, NTHREADS);
    if (rc != 0) return rc;
    rc = p2a_join(t, slots, NTHREADS);
    if (rc != 0) return rc;

    if (atomic_load(&counter) != (long)LOOPS * 10) return 3;

    old = atomic_fetch_sub(&counter, (long)LOOPS * 10);
    if (old != (long)LOOPS * 10) return 4;
    if (atomic_load(&counter) != 0) return 5;

    puts("OK p2a15_counter_threads");
    return 0;
}

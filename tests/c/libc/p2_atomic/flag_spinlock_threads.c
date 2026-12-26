#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_flag_test_and_set_explicit libc.stdatomic.atomic_flag_clear_explicit libc.stdatomic.ATOMIC_FLAG_INIT
// Four threads serialize on an atomic_flag spinlock and increment a plain
// (non-atomic) counter inside the critical section; the total is exact.
// ORACLE: any
// TIMEOUT: 30
#include "aux/p2a.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define NTHREADS 4
#define LOOPS 20000

static atomic_flag lock = ATOMIC_FLAG_INIT;
static long counter;

static void *worker(void *arg)
{
    p2a_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        while (atomic_flag_test_and_set_explicit(&lock, memory_order_acquire))
            ;
        counter++;
        atomic_flag_clear_explicit(&lock, memory_order_release);
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2a_slot_t slots[NTHREADS];
    int rc;

    rc = p2a_spawn(t, worker, slots, NTHREADS);
    if (rc != 0) return rc;
    rc = p2a_join(t, slots, NTHREADS);
    if (rc != 0) return rc;

    if (counter != (long)NTHREADS * LOOPS) return 3;

    puts("OK p2a16_flag_spinlock_threads");
    return 0;
}

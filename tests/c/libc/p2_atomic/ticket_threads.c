#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_int
// Four threads draw tickets with atomic_fetch_add; every ticket value in
// [0, N*LOOPS) is handed out exactly once and the counter ends at N*LOOPS.
// ORACLE: any
// TIMEOUT: 30
#include "aux/p2a.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define NTHREADS 4
#define LOOPS 10000

static atomic_int ticket;
static unsigned char seen[NTHREADS * LOOPS];

static void *worker(void *arg)
{
    p2a_slot_t *s = arg;
    for (int k = 0; k < LOOPS; k++) {
        int t = atomic_fetch_add(&ticket, 1);
        if (t < 0 || t >= NTHREADS * LOOPS) {
            s->err = 1;
            return 0;
        }
        if (seen[t]) {
            s->err = 2;
            return 0;
        }
        seen[t] = 1;
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2a_slot_t slots[NTHREADS];
    int rc;

    atomic_init(&ticket, 0);
    rc = p2a_spawn(t, worker, slots, NTHREADS);
    if (rc != 0) return rc;
    rc = p2a_join(t, slots, NTHREADS);
    if (rc != 0) return rc;

    for (int i = 0; i < NTHREADS * LOOPS; i++)
        if (!seen[i]) return 3;
    if (atomic_load(&ticket) != NTHREADS * LOOPS) return 4;

    puts("OK p2a18_ticket_threads");
    return 0;
}

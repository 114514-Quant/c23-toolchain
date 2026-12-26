#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_thread_fence libc.stdatomic.atomic_store_explicit libc.stdatomic.atomic_load_explicit libc.stdatomic.memory_order_relaxed
// Producer/consumer pair: the producer writes plain data, issues a release
// fence, then publishes the index with a relaxed store; the consumer spins on
// a relaxed load, issues an acquire fence, and must observe every data word.
// ORACLE: any
// TIMEOUT: 30
#include "aux/p2a.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define ITEMS 4096

static int data[ITEMS];
static atomic_int published;

static void *producer(void *arg)
{
    p2a_slot_t *s = arg;
    for (int i = 0; i < ITEMS; i++) {
        data[i] = i + 1;
        atomic_thread_fence(memory_order_release);
        atomic_store_explicit(&published, i + 1, memory_order_relaxed);
    }
    return 0;
}

static void *consumer(void *arg)
{
    p2a_slot_t *s = arg;
    long total = 0;
    int seen = 0;
    while (seen < ITEMS) {
        int p = atomic_load_explicit(&published, memory_order_relaxed);
        if (p > seen) {
            atomic_thread_fence(memory_order_acquire);
            for (int i = seen; i < p; i++)
                total += data[i];
            seen = p;
        }
    }
    if (total != (long)ITEMS * (ITEMS + 1) / 2)
        s->err = 1;
    return 0;
}

static void *worker(void *arg)
{
    p2a_slot_t *s = arg;
    if (s->idx == 0)
        return producer(s);
    return consumer(s);
}

int main(void)
{
    pthread_t t[2];
    p2a_slot_t slots[2];
    int rc;

    atomic_init(&published, 0);
    rc = p2a_spawn(t, worker, slots, 2);
    if (rc != 0) return rc;
    rc = p2a_join(t, slots, 2);
    if (rc != 0) return rc;

    if (atomic_load(&published) != ITEMS) return 3;

    puts("OK p2a14_fence_producer_consumer");
    return 0;
}

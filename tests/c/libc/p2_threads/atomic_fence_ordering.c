// FEATURES: libc.stdatomic.atomic_thread_fence libc.stdatomic.atomic_load libc.stdatomic.atomic_store
// Release/acquire via fences: data written before a release fence is visible
// to a reader after an acquire fence that observed the flag store.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>
#include <stdatomic.h>
#include "aux/p2t.h"

static atomic_int g_flag;
static long g_data;              /* plain: ordered by the fences */
static p2t_gate_t g_seen;

static void *writer(void *arg)
{
    p2t_slot_t *s = arg;
    g_data = 12345;
    atomic_thread_fence(memory_order_release);
    atomic_store_explicit(&g_flag, 1, memory_order_relaxed);
    return 0;
}

static void *reader(void *arg)
{
    p2t_slot_t *s = arg;
    while (!atomic_load_explicit(&g_flag, memory_order_relaxed))
        sched_yield();
    atomic_thread_fence(memory_order_acquire);
    if (g_data != 12345)
        s->err = 1;              /* read the stale data */
    return 0;
}

int main(void)
{
    pthread_t w, r;
    p2t_slot_t sw = { 0, 0 }, sr = { 0, 0 };

    atomic_init(&g_flag, 0);
    if (pthread_create(&r, 0, reader, &sr) != 0) return 1;
    if (pthread_create(&w, 0, writer, 0) != 0) return 2;
    if (pthread_join(w, 0) != 0) return 3;
    if (pthread_join(r, 0) != 0) return 4;
    if (sw.err || sr.err) return 5;
    return 0;
}

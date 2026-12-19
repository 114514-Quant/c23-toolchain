/* Barrier stress: 4 threads x 2500 rounds x 2 barriers (5000 phases, so the
 * 12-bit round counter in the barrier word wraps).  Each round every thread
 * must see all values of that round after the first barrier, and exactly one
 * thread per wait gets PTHREAD_BARRIER_SERIAL_THREAD.  Regression test for a
 * lost wakeup that deadlocked pthread_barrier_wait intermittently
 * (FIX-P2-MAN46). */
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait libc.pthread.pthread_barrier_destroy
// ORACLE: any
// TIMEOUT: 20
#define _GNU_SOURCE
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>

#define N 4
#define ROUNDS 2500

static pthread_barrier_t g_bar;
static atomic_long g_val[N];
static atomic_int g_bad;
static atomic_int g_serial;

static void *worker(void *arg)
{
    int idx = (int)(long)arg;
    for (int r = 0; r < ROUNDS; r++) {
        atomic_store(&g_val[idx], r);
        int rc = pthread_barrier_wait(&g_bar);
        if (rc == PTHREAD_BARRIER_SERIAL_THREAD)
            atomic_fetch_add(&g_serial, 1);
        else if (rc != 0)
            atomic_store(&g_bad, 1);
        for (int j = 0; j < N; j++)
            if (atomic_load(&g_val[j]) != r)
                atomic_store(&g_bad, 1);
        pthread_barrier_wait(&g_bar);
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    if (pthread_barrier_init(&g_bar, 0, N) != 0)
        return 1;
    for (long i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, worker, (void *)i) != 0)
            return 2;
    for (int i = 0; i < N; i++)
        pthread_join(t[i], 0);
    pthread_barrier_destroy(&g_bar);
    printf("bad=%d serial=%d\n", atomic_load(&g_bad), atomic_load(&g_serial));
    return 0;
}

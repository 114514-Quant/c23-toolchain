#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait libc.pthread.pthread_barrier_destroy
// Four threads meet at a barrier: exactly one gets
// PTHREAD_BARRIER_SERIAL_THREAD, the others get 0, and all of them observe
// the round complete.  The counters are updated under a mutex: the four
// threads leave the barrier together, so a plain ++ could lose an update.
// ORACLE: any
#include <pthread.h>

#define NPART 4

static pthread_barrier_t bar;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;   /* guards the counters */
static volatile int arrived, serial_count, zero_count, bad, err;

static void *worker(void *arg)
{
    (void)arg;
    int r = pthread_barrier_wait(&bar);
    if (r != 0 && r != PTHREAD_BARRIER_SERIAL_THREAD) { err = 1; return 0; }
    pthread_mutex_lock(&mu);
    if (r == PTHREAD_BARRIER_SERIAL_THREAD) serial_count++;
    else zero_count++;
    arrived++;
    pthread_mutex_unlock(&mu);
    return 0;
}

int main(void)
{
    pthread_t t[NPART];
    if (pthread_barrier_init(&bar, 0, NPART) != 0) return 2;
    for (int i = 0; i < NPART; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0) return 3;
    for (int i = 0; i < NPART; i++)
        if (pthread_join(t[i], 0) != 0) return 4;
    if (err) return 5;
    if (arrived != NPART) return 6;
    if (serial_count != 1) return 7;            /* exactly one serial thread */
    if (zero_count != NPART - 1) return 8;
    if (pthread_barrier_destroy(&bar) != 0) return 9;
    return 0;
}

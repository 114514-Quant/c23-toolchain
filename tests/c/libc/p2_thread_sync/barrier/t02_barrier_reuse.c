#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait libc.pthread.pthread_barrier_destroy
// A barrier is reusable: the same four threads cross it 50 times, and each
// round records exactly one serial thread.
// ORACLE: any
#include <pthread.h>

#define NPART 4
#define ROUNDS 50

static pthread_barrier_t bar;
static volatile int serials[ROUNDS];
static volatile int err;

static void *worker(void *arg)
{
    (void)arg;
    for (int round = 0; round < ROUNDS; round++) {
        int r = pthread_barrier_wait(&bar);
        if (r != 0 && r != PTHREAD_BARRIER_SERIAL_THREAD) { err = 1; return 0; }
        if (r == PTHREAD_BARRIER_SERIAL_THREAD) serials[round]++;
    }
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
    for (int round = 0; round < ROUNDS; round++)
        if (serials[round] != 1) return 6;      /* each round: exactly one serial */
    if (pthread_barrier_destroy(&bar) != 0) return 7;
    return 0;
}

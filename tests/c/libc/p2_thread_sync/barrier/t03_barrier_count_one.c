#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait
// A count-1 barrier is a no-op meeting point: every wait returns
// PTHREAD_BARRIER_SERIAL_THREAD immediately, repeatedly.
// ORACLE: any
#include <pthread.h>

#define ROUNDS 100

int main(void)
{
    pthread_barrier_t bar;
    if (pthread_barrier_init(&bar, 0, 1) != 0) return 1;
    for (int i = 0; i < ROUNDS; i++)
        if (pthread_barrier_wait(&bar) != PTHREAD_BARRIER_SERIAL_THREAD) return 2;
    if (pthread_barrier_destroy(&bar) != 0) return 3;
    return 0;
}

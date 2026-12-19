#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_barrier_init libc.pthread.pthread_barrier_wait libc.pthread.pthread_barrier_destroy
// Barrier init rejects a zero count with EINVAL; a valid count-1 barrier
// works and destroys cleanly.
// ORACLE: any
#include <errno.h>
#include <pthread.h>

int main(void)
{
    pthread_barrier_t bar;
    if (pthread_barrier_init(&bar, 0, 0) != EINVAL) return 1;
    if (pthread_barrier_init(&bar, 0, 1) != 0) return 2;
    if (pthread_barrier_wait(&bar) != PTHREAD_BARRIER_SERIAL_THREAD) return 3;
    if (pthread_barrier_destroy(&bar) != 0) return 4;
    return 0;
}

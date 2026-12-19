#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_spin_init libc.pthread.pthread_spin_lock libc.pthread.pthread_spin_trylock libc.pthread.pthread_spin_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// Two threads hammer a spinlock-protected counter; trylock fails while the
// lock is held by the other thread at least once under contention.
// ORACLE: any
#include <errno.h>
#include <pthread.h>

#define NTHREADS 2
#define ITERS 20000

static pthread_spinlock_t spin;
static long counter;
static volatile int err;

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_spin_lock(&spin)) { err = 1; return 0; }
        counter++;
        if (pthread_spin_unlock(&spin)) { err = 2; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    if (pthread_spin_init(&spin, 0))
        return 3;
    if (pthread_spin_trylock(&spin))
        return 4;                           /* free: must succeed */
    if (pthread_spin_trylock(&spin) != EBUSY)
        return 5;                           /* held: must fail */
    pthread_spin_unlock(&spin);

    for (int i = 0; i < NTHREADS; i++)
        if (pthread_create(&t[i], 0, worker, 0))
            return 6;
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_join(t[i], 0))
            return 7;
    if (err)
        return err;
    if (counter != (long)NTHREADS * ITERS)
        return 8;
    if (pthread_spin_destroy(&spin))
        return 9;
    return 0;
}

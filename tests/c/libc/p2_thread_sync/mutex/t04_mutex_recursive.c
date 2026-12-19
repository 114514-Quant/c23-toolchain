#define _GNU_SOURCE 1
// FEATURES: libc.pthread.pthread_mutexattr_settype libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.PTHREAD_MUTEX_RECURSIVE
// A recursive mutex can be locked several times by its owner and needs as
// many unlocks; two threads then use it for a counted section.
// ORACLE: any
#include <errno.h>
#include <pthread.h>

#define NTHREADS 2
#define ITERS 5000

static pthread_mutex_t m;
static long counter;
static int err;

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
        if (pthread_mutex_lock(&m) != 0) { err = 2; return 0; }   /* nested */
        counter++;
        if (pthread_mutex_unlock(&m) != 0) { err = 3; return 0; }
        if (pthread_mutex_unlock(&m) != 0) { err = 4; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    pthread_mutexattr_t attr;
    if (pthread_mutexattr_init(&attr) != 0) return 1;
    if (pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE) != 0) return 2;
    if (pthread_mutex_init(&m, &attr) != 0) return 3;
    if (pthread_mutexattr_destroy(&attr) != 0) return 3;

    /* single-threaded nesting: three deep, then three unlocks */
    if (pthread_mutex_lock(&m) != 0) return 4;
    if (pthread_mutex_lock(&m) != 0) return 5;
    if (pthread_mutex_lock(&m) != 0) return 6;
    if (pthread_mutex_unlock(&m) != 0) return 7;
    if (pthread_mutex_unlock(&m) != 0) return 8;
    if (pthread_mutex_unlock(&m) != 0) return 9;

    for (int i = 0; i < NTHREADS; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0) return 10;
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_join(t[i], 0) != 0) return 11;
    if (err) return 12 + err;
    if (counter != (long)NTHREADS * ITERS) return 13;
    if (pthread_mutex_destroy(&m) != 0) return 14;
    return 0;
}

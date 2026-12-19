// FEATURES: libc.pthread.pthread_mutex_init libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// Four threads increment a shared counter 10000 times each under one mutex;
// the final count must be exactly 40000.
// ORACLE: any
// TIMEOUT: 20
#include <pthread.h>

#define NTHREADS 4
#define ITERS 10000

static pthread_mutex_t m;
static long counter;
static int err;

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
        counter++;
        if (pthread_mutex_unlock(&m) != 0) { err = 2; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    if (pthread_mutex_init(&m, 0) != 0) return 1;
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0) return 2;
    for (int i = 0; i < ITERS; i++) {
        if (pthread_mutex_lock(&m) != 0) return 3;
        counter++;
        if (pthread_mutex_unlock(&m) != 0) return 4;
    }
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_join(t[i], 0) != 0) return 5;
    if (err) return 6 + err;
    if (counter != (long)NTHREADS * ITERS + ITERS) return 7;
    if (pthread_mutex_destroy(&m) != 0) return 8;
    return 0;
}

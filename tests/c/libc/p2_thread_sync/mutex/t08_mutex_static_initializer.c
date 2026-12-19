// FEATURES: libc.pthread.PTHREAD_MUTEX_INITIALIZER libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// A statically initialized mutex (PTHREAD_MUTEX_INITIALIZER) works without
// pthread_mutex_init: two threads increment through it.
// ORACLE: any
#include <pthread.h>

#define NTHREADS 2
#define ITERS 10000

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static long counter;

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERS; i++) {
        pthread_mutex_lock(&m);
        counter++;
        pthread_mutex_unlock(&m);
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0) return 1;
    for (int i = 0; i < NTHREADS; i++)
        if (pthread_join(t[i], 0) != 0) return 2;
    if (counter != (long)NTHREADS * ITERS) return 3;
    return 0;
}

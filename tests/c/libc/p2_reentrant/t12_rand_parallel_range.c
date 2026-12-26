#define _GNU_SOURCE
// FEATURES: libc.stdlib.rand libc.stdlib.srand libc.pthread.pthread_create libc.pthread.pthread_join
// rand() is serialized internally: four threads call it thousands of times
// concurrently; every value must stay within [0, RAND_MAX] and the shared
// sequence state must not corrupt (no crash, no out-of-range value).
#include <stdlib.h>
#include <pthread.h>

#define N 4
#define ITERS 2000

static pthread_barrier_t bar;
static volatile int bad;

static void *w(void *arg)
{
    (void)arg;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ITERS; i++) {
        int v = rand();
        if (v < 0 || v > RAND_MAX) { bad = 1; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    srand(12345);
    if (pthread_barrier_init(&bar, 0, N) != 0) return 2;
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, 0) != 0) return 3;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 4;
    return bad;
}

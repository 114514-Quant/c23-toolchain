#define _GNU_SOURCE
// FEATURES: libc.stdlib_posix.rand_r libc.pthread.pthread_create libc.pthread.pthread_join
// rand_r() keeps its state in the caller's seed object: threads seeding it
// with the same value must all observe the identical sequence, and the
// sequences must be independent of other threads' calls.
#include <stdlib.h>
#include <pthread.h>

#define N 4
#define ITERS 500

static unsigned seq[N][ITERS];
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    unsigned seed = 42u + (unsigned)id * 1000u;
    for (int i = 0; i < ITERS; i++)
        seq[id][i] = (unsigned)rand_r(&seed);
    return 0;
}

int main(void)
{
    pthread_t t[N];
    for (long i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)i) != 0) return 2;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 3;
    /* each thread's sequence must equal a fresh local run of the same seed */
    for (long id = 0; id < N; id++) {
        unsigned seed = 42u + (unsigned)id * 1000u;
        for (int i = 0; i < ITERS; i++) {
            unsigned v = (unsigned)rand_r(&seed);
            if (seq[id][i] != v) { fails = 1; break; }
        }
        if (fails) break;
    }
    return fails;
}

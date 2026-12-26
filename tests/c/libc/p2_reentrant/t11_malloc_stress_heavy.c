#define _GNU_SOURCE
// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.stdlib.realloc libc.pthread.pthread_create
// Eight threads churn the allocator with pseudo-random sizes (small slab
// path and large mapping path mixed) for many rounds; any corruption of the
// free lists or headers shows up as a wrong byte or a failed allocation.
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define N 8
#define ROUNDS 200

static pthread_barrier_t bar;
static volatile int fails;

/* per-thread LCG so the size pattern is deterministic but thread-specific */
static unsigned next(unsigned *s) { *s = *s * 1103515245u + 12345u; return *s; }

static void *w(void *arg)
{
    long id = (long)arg;
    unsigned seed = (unsigned)(id * 7919u + 13u);
    pthread_barrier_wait(&bar);
    for (int r = 0; r < ROUNDS; r++) {
        size_t sz = 8 + (next(&seed) % 6000);
        char *p = malloc(sz);
        if (!p) { fails = 1; return 0; }
        memset(p, (int)(id + 1), sz);
        p = realloc(p, sz * 2 + 64);
        if (!p) { fails = 2; return 0; }
        for (size_t i = 0; i < sz; i++)
            if ((unsigned char)p[i] != (unsigned char)(id + 1)) { fails = 3; return 0; }
        free(p);
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    if (pthread_barrier_init(&bar, 0, N) != 0) return 2;
    for (long i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)i) != 0) return 3;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 4;
    return fails;
}

#define _GNU_SOURCE
// FEATURES: libc.stdlib.calloc libc.stdlib.free libc.pthread.pthread_create
// calloc() must hand out fully zeroed blocks even when many threads
// allocate and free concurrently (no recycled garbage may show up).
#include <stdlib.h>
#include <pthread.h>

#define N 4
#define ROUNDS 100

static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    pthread_barrier_wait(&bar);
    for (int r = 0; r < ROUNDS; r++) {
        size_t n = (size_t)(1 + (int)((id * 13 + r * 5) % 300));
        size_t sz = (size_t)(1 + (int)((id * 7 + r) % 60));
        unsigned char *p = calloc(n, sz);
        if (!p) { fails = 1; return 0; }
        for (size_t i = 0; i < n * sz; i++)
            if (p[i] != 0) { fails = 2; return 0; }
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

#define _GNU_SOURCE
// FEATURES: libc.stdlib.realloc libc.stdlib.malloc libc.stdlib.free libc.pthread.pthread_create
// Threads grow and shrink buffers with realloc(); the bytes below the new
// size must survive every reallocation.
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define N 4
#define ROUNDS 60

static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    pthread_barrier_wait(&bar);
    for (int r = 0; r < ROUNDS; r++) {
        size_t sz = 16 + (size_t)(id * 11);
        unsigned char *p = malloc(sz);
        if (!p) { fails = 1; return 0; }
        memset(p, (int)id, sz);
        for (int step = 0; step < 6; step++) {
            size_t nsz = sz + (size_t)(step * 40 + (int)id);
            unsigned char *q = realloc(p, nsz);
            if (!q) { fails = 2; return 0; }
            for (size_t i = 0; i < sz; i++)
                if (q[i] != (unsigned char)id) { fails = 3; return 0; }
            memset(q + sz, (int)id, nsz - sz);
            sz = nsz;
            p = q;
        }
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

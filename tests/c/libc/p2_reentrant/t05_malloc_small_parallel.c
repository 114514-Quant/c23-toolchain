#define _GNU_SOURCE
// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.pthread.pthread_create
// Four threads allocate, fill and free small blocks of many sizes at the
// same time; every block must hold the writer's pattern until its own free.
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#define N 4
#define ROUNDS 120

static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    pthread_barrier_wait(&bar);
    for (int r = 0; r < ROUNDS; r++) {
        size_t sz = (size_t)(1 + (int)((id * 31 + r * 7) % 128));
        unsigned char *p = malloc(sz);
        if (!p) { fails = 1; return 0; }
        memset(p, (int)(id * 17 + r), sz);
        for (size_t i = 0; i < sz; i++)
            if (p[i] != (unsigned char)(id * 17 + r)) { fails = 2; return 0; }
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

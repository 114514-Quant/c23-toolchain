#define _GNU_SOURCE
// FEATURES: libc.stdlib.aligned_alloc libc.stdlib.memalignment libc.stdlib.free libc.pthread.pthread_create
// Threads allocate over-aligned blocks concurrently; every pointer must
// satisfy its requested alignment (checked with memalignment and directly).
#include <stdlib.h>
#include <pthread.h>

#define N 4
#define ROUNDS 40

static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    pthread_barrier_wait(&bar);
    for (int r = 0; r < ROUNDS; r++) {
        size_t align = 16u << ((int)id + r) % 9;      /* 16..4096 */
        size_t size = 64 + (size_t)((id * 53 + r * 17) % 4000);
        void *p = aligned_alloc(align, size);
        if (!p) { fails = 1; return 0; }
        if (((unsigned long)p & (align - 1)) != 0) { fails = 2; return 0; }
        if (memalignment(p) < align) { fails = 3; return 0; }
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

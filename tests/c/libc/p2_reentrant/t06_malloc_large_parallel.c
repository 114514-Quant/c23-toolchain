#define _GNU_SOURCE
// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.pthread.pthread_create
// Threads allocate large blocks (the direct-mapping path, user size above
// the slab limit) concurrently, write every byte, verify and free.
#include <stdlib.h>
#include <string.h>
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
        size_t sz = 5000 + (size_t)((id * 9973 + r * 104729) % 95000);
        unsigned char *p = malloc(sz);
        if (!p) { fails = 1; return 0; }
        memset(p, 0x5a, sz);
        p[0] = (unsigned char)id;
        p[sz - 1] = (unsigned char)(id + 1);
        if (p[0] != (unsigned char)id || p[sz - 1] != (unsigned char)(id + 1)) {
            fails = 2;
            return 0;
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

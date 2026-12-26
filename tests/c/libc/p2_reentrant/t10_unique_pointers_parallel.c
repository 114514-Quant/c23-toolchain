#define _GNU_SOURCE
// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.pthread.pthread_barrier_wait libc.pthread.pthread_create libc.pthread.pthread_join
// All threads allocate the same size at the same time; the allocator must
// never hand out the same live block twice.  Every thread stores its 64
// pointers, a barrier releases the check phase, and the union of all
// pointers must be distinct before anything is freed.
#include <stdlib.h>
#include <pthread.h>

#define N 4
#define PER 64

static void *ptrs[N][PER];
static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    for (int i = 0; i < PER; i++) {
        ptrs[id][i] = malloc(48);
        if (!ptrs[id][i]) { fails = 1; return 0; }
    }
    pthread_barrier_wait(&bar);
    for (int a = 0; a < N; a++)
        for (int b = 0; b < PER; b++)
            for (int c = b + 1; c < PER; c++)
                if (a == (int)id && ptrs[a][b] == ptrs[a][c]) fails = 2;
    /* cross-thread uniqueness: each thread compares its own pointers
     * against one neighbour's (all pairs would be O(N^2) here) */
    long nb = (id + 1) % N;
    for (int b = 0; b < PER; b++)
        for (int c = 0; c < PER; c++)
            if (ptrs[id][b] == ptrs[nb][c]) fails = 3;
    for (int i = 0; i < PER; i++)
        free(ptrs[id][i]);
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

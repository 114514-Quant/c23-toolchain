// FEATURES: libc.errno.errno libc.pthread.pthread_create libc.pthread.pthread_join libc.pthread.pthread_barrier_wait libc.sched.sched_yield libc.unistd.close
// Each thread keeps its own errno: after assigning a thread-specific value
// and running failing syscalls in a loop, every thread only ever observes
// its own value (glibc: errno is thread-local).
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#define N 4
#define ITERS 200

static pthread_barrier_t bar;
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg + 1;          /* 1..N; 0 would be ambiguous */
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ITERS; i++) {
        errno = 1000 + (int)id;
        sched_yield();
        if (errno != 1000 + (int)id) { fails = 1; return 0; }
        close(-1);                    /* must set this thread's errno to EBADF */
        if (errno != EBADF) { fails = 2; return 0; }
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

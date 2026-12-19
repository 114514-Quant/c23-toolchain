// FEATURES: libc.errno.errno libc.unistd.close libc.unistd.unlink libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// Threads perform different failing system calls at the same time; each
// thread must observe the errno of its own call, never another thread's.
// (glibc: EBADF from close(-1), ENOENT from unlink of a missing path.)
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

#define N 3
#define ITERS 150

static pthread_barrier_t bar;
static volatile int fails;

static void *close_thread(void *arg)
{
    (void)arg;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ITERS; i++) {
        close(-1);
        if (errno != EBADF) { fails = 1; return 0; }
        sched_yield();
    }
    return 0;
}

static void *unlink_thread(void *arg)
{
    (void)arg;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ENOENT + 1; i++) {   /* keep the loop count opaque */
        if (i >= ITERS) break;
        unlink("/nonexistent-p2-reentrant-t02");
        if (errno != ENOENT) { fails = 2; return 0; }
        sched_yield();
    }
    return 0;
}

static void *close_big_thread(void *arg)
{
    (void)arg;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ITERS; i++) {
        close(1000000 + i);          /* beyond the fd table: EBADF */
        if (errno != EBADF) { fails = 3; return 0; }
        sched_yield();
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    if (pthread_barrier_init(&bar, 0, N) != 0) return 2;
    if (pthread_create(&t[0], 0, close_thread, 0) != 0) return 3;
    if (pthread_create(&t[1], 0, unlink_thread, 0) != 0) return 3;
    if (pthread_create(&t[2], 0, close_big_thread, 0) != 0) return 3;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 4;
    return fails;
}

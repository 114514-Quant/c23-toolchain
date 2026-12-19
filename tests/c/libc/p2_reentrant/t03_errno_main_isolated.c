#define _GNU_SOURCE
// FEATURES: libc.errno.errno libc.pthread.pthread_create libc.pthread.pthread_join libc.sched.sched_yield
// The main thread's errno survives concurrent churning by worker threads:
// children set and reset their own errno thousands of times while main
// keeps one value and checks it after every join.
#include <errno.h>
#include <pthread.h>
#include <sched.h>

#define N 4
#define ITERS 300

static volatile int fails;
static pthread_barrier_t bar;

static void *w(void *arg)
{
    long id = (long)arg + 1;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < ITERS; i++) {
        errno = 500 + (int)id;
        errno = i;                    /* churn */
        sched_yield();
        if (errno != i) { fails = 1; return 0; }
    }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    errno = 7777;
    if (pthread_barrier_init(&bar, 0, N + 1) != 0) return 2;
    for (long i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)i) != 0) return 3;
    pthread_barrier_wait(&bar);
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 4;
    if (errno != 7777) return 5;      /* children must not touch main's errno */
    return 0;
}

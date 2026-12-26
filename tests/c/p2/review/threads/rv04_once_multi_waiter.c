// FEATURES: libc.pthread.pthread_once libc.pthread.pthread_create libc.pthread.pthread_join
/* rv04 — PH2-PTHREAD-CORE: pthread_once wakes only one waiter.
 *
 * libc/src/thread/core/pthread_once.c ends the init routine with
 * __a_futex_wake(once_control, -1).  The kernel futex FUTEX_WAKE with a
 * negative nr_wake wakes exactly one waiter (the kernel breaks after the
 * first wake), so with N > 1 threads blocked in pthread_once the remaining
 * N-1 waiters sleep forever.
 *
 * Reproduction: 4 threads call pthread_once; the init routine spins until all
 * 4 threads have arrived, guaranteeing 3 threads are already blocked in the
 * futex wait when the wake fires.  On c23cc two waiters are never woken and
 * the test times out; on glibc all four threads return.
 */
// TIMEOUT: 5
#include <stdio.h>
#include <stdlib.h>

typedef unsigned long pthread_t;
typedef int pthread_once_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);
extern int pthread_once(pthread_once_t *, void (*)(void));

static pthread_once_t once_ctl;         /* zero == PTHREAD_ONCE_INIT */
static volatile int arrived, init_done;

static void init_fn(void)
{
    while (arrived < 4)
        for (volatile int i = 0; i < 1000; i++)
            ;                           /* let the other threads block in once */
    init_done = 1;
}

static void *worker(void *arg)
{
    (void)arg;
    arrived++;
    if (pthread_once(&once_ctl, init_fn) != 0)
        return (void *)3;
    if (!init_done)
        return (void *)1;               /* returned before init completed */
    return 0;
}

int main(void)
{
    pthread_t t[4];
    void *res;

    for (int i = 0; i < 4; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0)
            return 2;
    for (int i = 0; i < 4; i++) {
        if (pthread_join(t[i], &res) != 0)
            return 3;
        if (res != 0) {
            printf("worker %d stuck in pthread_once (code %ld)\n", i, (long)res);
            return 1;
        }
    }
    return 0;
}

// FEATURES: libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_broadcast libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join
/* rv13 — control test (expected to pass on both c23cc and glibc): a condition
 * variable broadcast wakes all waiters, each waiter reacquires the mutex
 * before returning, and the shared counter under the mutex is exact.
 * Complements the sync suites by covering the wake-all path end to end.
 */
#include <stdio.h>

typedef unsigned long pthread_t;
typedef struct { int __i[10]; } pthread_mutex_t;
typedef struct { int __i[12]; } pthread_cond_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);
extern int pthread_mutex_lock(pthread_mutex_t *);
extern int pthread_mutex_unlock(pthread_mutex_t *);
extern int pthread_cond_wait(pthread_cond_t *, pthread_mutex_t *);
extern int pthread_cond_broadcast(pthread_cond_t *);

static pthread_mutex_t m;              /* all-zero == default (NORMAL) */
static pthread_cond_t c;               /* all-zero == default */
static volatile int ready, count;

static void *worker(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&m);
    while (!ready)
        pthread_cond_wait(&c, &m);
    count++;
    pthread_mutex_unlock(&m);
    return 0;
}

int main(void)
{
    pthread_t t[4];
    void *res;

    for (int i = 0; i < 4; i++)
        if (pthread_create(&t[i], 0, worker, 0) != 0)
            return 2;
    /* give the workers time to block on the condvar before broadcasting */
    for (volatile int i = 0; i < 2000000; i++)
        ;
    pthread_mutex_lock(&m);
    ready = 1;
    pthread_cond_broadcast(&c);
    pthread_mutex_unlock(&m);
    for (int i = 0; i < 4; i++)
        if (pthread_join(t[i], &res) != 0)
            return 3;
    if (count != 4) {
        printf("broadcast woke only %d of 4 waiters\n", count);
        return 1;
    }
    return 0;
}

#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.pthread.pthread_rwlock_init libc.pthread.pthread_rwlock_rdlock libc.pthread.pthread_rwlock_unlock libc.pthread.pthread_rwlock_tryrdlock libc.pthread.pthread_rwlock_trywrlock
// Several readers hold the lock simultaneously: all four readers register
// inside a read-held section, so the observed concurrency reaches 4; trywr
// fails while readers hold it and succeeds once it is free.  The shared
// counters are updated under a mutex: a plain ++ from four readers at once
// could lose an update and under-report the overlap.
// ORACLE: any
#include <errno.h>
#include <stdint.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>

#define NREADERS 4

static pthread_rwlock_t rw;
static pthread_mutex_t cnt_mu = PTHREAD_MUTEX_INITIALIZER;  /* guards inside/max_inside */
static int inside;                          /* readers currently inside */
static int max_inside;
static volatile int parked[NREADERS], released, err;

static int spin_until(volatile int *flag)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    if (*flag) return 0;
    for (;;) {
        if (*flag) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static void *reader(void *arg)
{
    int me = (int)(intptr_t)arg;
    if (pthread_rwlock_rdlock(&rw) != 0) { err = 1; return 0; }
    pthread_mutex_lock(&cnt_mu);
    int now = ++inside;
    if (now > max_inside) max_inside = now;
    pthread_mutex_unlock(&cnt_mu);
    parked[me] = 1;
    while (!released)
        sched_yield();
    pthread_mutex_lock(&cnt_mu);
    --inside;
    pthread_mutex_unlock(&cnt_mu);
    if (pthread_rwlock_unlock(&rw) != 0) err = 2;
    return 0;
}

int main(void)
{
    pthread_t t[NREADERS];
    if (pthread_rwlock_init(&rw, 0) != 0) return 3;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_create(&t[i], 0, reader, (void *)(intptr_t)i) != 0) return 4;
    for (int i = 0; i < NREADERS; i++)
        if (spin_until(&parked[i])) return 5;       /* a reader never parked */
    if (pthread_rwlock_trywrlock(&rw) != EBUSY) return 6;   /* readers hold it */
    released = 1;
    for (int i = 0; i < NREADERS; i++)
        if (pthread_join(t[i], 0) != 0) return 7;
    if (err) return err;
    pthread_mutex_lock(&cnt_mu);
    int seen_max = max_inside;
    pthread_mutex_unlock(&cnt_mu);
    if (seen_max < NREADERS) return 8;            /* readers did not overlap */
    if (pthread_rwlock_tryrdlock(&rw) != 0) return 9;
    if (pthread_rwlock_trywrlock(&rw) != EBUSY) return 10;
    if (pthread_rwlock_unlock(&rw) != 0) return 11;
    if (pthread_rwlock_trywrlock(&rw) != 0) return 12;      /* free now */
    if (pthread_rwlock_unlock(&rw) != 0) return 13;
    if (pthread_rwlock_destroy(&rw) != 0) return 14;
    return 0;
}

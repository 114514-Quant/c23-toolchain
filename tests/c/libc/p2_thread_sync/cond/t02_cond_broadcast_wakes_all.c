// FEATURES: libc.pthread.pthread_cond_broadcast libc.pthread.pthread_cond_wait libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock libc.pthread.pthread_create libc.pthread.pthread_join
// Four waiters park on one condition variable; one broadcast wakes all of
// them (each waiter records that it woke).
// ORACLE: any
#include <pthread.h>
#include <stdint.h>
#include <sched.h>
#include <time.h>

#define NWAITERS 4

static pthread_mutex_t m;
static pthread_cond_t c;
static volatile int parked[NWAITERS], woke[NWAITERS], err;

static int all_parked(void)
{
    for (int i = 0; i < NWAITERS; i++)
        if (!parked[i]) return 0;
    return 1;
}

static int spin_until(int (*f)(void))
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (f()) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static void *waiter(void *arg)
{
    int me = (int)(intptr_t)arg;
    if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
    parked[me] = 1;
    if (pthread_cond_wait(&c, &m) != 0) { err = 2; pthread_mutex_unlock(&m); return 0; }
    woke[me] = 1;
    pthread_mutex_unlock(&m);
    return 0;
}

int main(void)
{
    pthread_t t[NWAITERS];
    if (pthread_mutex_init(&m, 0) != 0) return 3;
    if (pthread_cond_init(&c, 0) != 0) return 4;
    for (int i = 0; i < NWAITERS; i++)
        if (pthread_create(&t[i], 0, waiter, (void *)(intptr_t)i) != 0) return 5;
    if (spin_until(all_parked)) return 6;
    pthread_mutex_lock(&m);
    pthread_mutex_unlock(&m);
    if (pthread_cond_broadcast(&c) != 0) return 7;
    for (int i = 0; i < NWAITERS; i++)
        if (pthread_join(t[i], 0) != 0) return 8;
    if (err) return err;
    for (int i = 0; i < NWAITERS; i++)
        if (!woke[i]) return 9;                 /* a waiter missed the broadcast */
    return 0;
}

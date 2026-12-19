// FEATURES: libc.pthread.pthread_cond_init libc.pthread.pthread_cond_wait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// One waiter parks on the condition variable; a signal from main wakes it
// and the waiter re-locks the mutex before returning.
// ORACLE: any
#include <pthread.h>
#include <sched.h>
#include <time.h>

static pthread_mutex_t m;
static pthread_cond_t c;
static volatile int parked, released, err;

static int spin_until(volatile int *flag)
{
    struct timespec s, n;
    timespec_get(&s, TIME_UTC);
    for (;;) {
        if (*flag) return 0;
        timespec_get(&n, TIME_UTC);
        if (n.tv_sec - s.tv_sec >= 5) return 1;
        sched_yield();
    }
}

static void *waiter(void *arg)
{
    (void)arg;
    if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
    parked = 1;
    while (!released)
        if (pthread_cond_wait(&c, &m) != 0) { err = 2; break; }
    if (pthread_mutex_unlock(&m) != 0) err = 3;
    return 0;
}

int main(void)
{
    pthread_t t;
    if (pthread_mutex_init(&m, 0) != 0) return 4;
    if (pthread_cond_init(&c, 0) != 0) return 5;
    if (pthread_create(&t, 0, waiter, 0) != 0) return 6;
    if (spin_until(&parked)) return 7;          /* waiter never parked */
    pthread_mutex_lock(&m);
    released = 1;
    pthread_mutex_unlock(&m);
    if (pthread_cond_signal(&c) != 0) return 8;
    if (pthread_join(t, 0) != 0) return 9;
    if (err) return err;
    if (pthread_cond_destroy(&c) != 0) return 10;
    if (pthread_mutex_destroy(&m) != 0) return 11;
    return 0;
}

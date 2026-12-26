// FEATURES: libc.pthread.pthread_cond_timedwait libc.pthread.pthread_cond_signal libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// timedwait rejects a past deadline with ETIMEDOUT and an invalid tv_nsec
// with EINVAL; a signalled waiter returns 0 before its deadline.
// ORACLE: any
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <time.h>

static pthread_mutex_t m;
static pthread_cond_t c;
static volatile int parked, released, err;

static void *waiter(void *arg)
{
    (void)arg;
    if (pthread_mutex_lock(&m) != 0) { err = 1; return 0; }
    parked = 1;
    while (!released) {
        struct timespec dl;
        timespec_get(&dl, TIME_UTC);
        dl.tv_nsec += 300 * 1000000L;
        if (dl.tv_nsec >= 1000000000L) { dl.tv_nsec -= 1000000000L; dl.tv_sec++; }
        if (pthread_cond_timedwait(&c, &m, &dl) != 0) { err = 2; break; }
    }
    pthread_mutex_unlock(&m);
    return 0;
}

int main(void)
{
    if (pthread_mutex_init(&m, 0) != 0) return 3;
    if (pthread_cond_init(&c, 0) != 0) return 4;

    /* past deadline: immediate ETIMEDOUT */
    pthread_mutex_lock(&m);
    struct timespec dl;
    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec -= 10 * 1000000L;
    if (dl.tv_nsec < 0) { dl.tv_nsec += 1000000000L; dl.tv_sec--; }
    if (pthread_cond_timedwait(&c, &m, &dl) != ETIMEDOUT) return 5;
    pthread_mutex_unlock(&m);

    /* invalid tv_nsec: EINVAL */
    pthread_mutex_lock(&m);
    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec = 1000000001L;
    if (pthread_cond_timedwait(&c, &m, &dl) != EINVAL) return 6;
    pthread_mutex_unlock(&m);

    /* a signalled waiter returns 0 before its deadline */
    parked = released = 0;
    pthread_t t;
    if (pthread_create(&t, 0, waiter, 0) != 0) return 8;
    for (int i = 0; i < 50000000 && !parked; i++)
        sched_yield();
    if (!parked) return 9;
    pthread_mutex_lock(&m);
    released = 1;
    pthread_mutex_unlock(&m);
    pthread_cond_signal(&c);
    if (pthread_join(t, 0) != 0) return 10;
    if (err) return err;
    return 0;
}

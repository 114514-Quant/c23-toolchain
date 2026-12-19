// FEATURES: libc.pthread.pthread_mutex_timedlock libc.pthread.pthread_mutex_lock libc.pthread.pthread_mutex_unlock
// timedlock with a deadline already in the past returns ETIMEDOUT immediately
// while another lock is held; with a future deadline it acquires once the
// mutex is free.
// ORACLE: any
// TIMEOUT: 20
#include <errno.h>
#include <pthread.h>
#include <time.h>

static pthread_mutex_t m;

static struct timespec past_deadline(void)
{
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    ts.tv_nsec -= 20 * 1000000L;            /* 20 ms ago */
    if (ts.tv_nsec < 0) { ts.tv_nsec += 1000000000L; ts.tv_sec--; }
    return ts;
}

int main(void)
{
    if (pthread_mutex_init(&m, 0) != 0) return 1;
    if (pthread_mutex_lock(&m) != 0) return 2;

    struct timespec dl = past_deadline();
    long t0 = dl.tv_sec;
    int r = pthread_mutex_timedlock(&m, &dl);
    if (r != ETIMEDOUT) return 3;
    if (dl.tv_sec != t0) return 4;          /* deadline must not be rewritten */

    pthread_mutex_unlock(&m);
    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec += 500 * 1000000L;           /* 500 ms from now */
    if (dl.tv_nsec >= 1000000000L) { dl.tv_nsec -= 1000000000L; dl.tv_sec++; }
    if (pthread_mutex_timedlock(&m, &dl) != 0) return 5;
    if (pthread_mutex_unlock(&m) != 0) return 6;
    if (pthread_mutex_destroy(&m) != 0) return 7;
    return 0;
}

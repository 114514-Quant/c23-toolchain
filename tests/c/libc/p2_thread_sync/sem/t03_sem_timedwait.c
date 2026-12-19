// FEATURES: libc.semaphore.sem_init libc.semaphore.sem_timedwait libc.semaphore.sem_post libc.semaphore.sem_destroy
// sem_timedwait with a deadline already in the past returns -1 with errno
// ETIMEDOUT; with a future deadline it succeeds once a post arrives.
// ORACLE: any
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>

static sem_t s;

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
    if (sem_init(&s, 0, 0) != 0)
        return 1;

    struct timespec dl = past_deadline();
    if (sem_timedwait(&s, &dl) == 0)
        return 2;                           /* empty + past deadline: must fail */
    if (errno != ETIMEDOUT)
        return 3;

    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec += 500 * 1000000L;           /* 500 ms from now */
    if (dl.tv_nsec >= 1000000000L) { dl.tv_nsec -= 1000000000L; dl.tv_sec++; }
    if (sem_post(&s) != 0)
        return 4;
    if (sem_timedwait(&s, &dl) != 0)
        return 5;                           /* posted: must succeed */
    if (sem_destroy(&s) != 0)
        return 6;
    return 0;
}

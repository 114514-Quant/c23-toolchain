// FEATURES: libc.threads.mtx_init libc.threads.mtx_lock libc.threads.mtx_unlock libc.threads.mtx_trylock libc.threads.mtx_timedlock libc.threads.mtx_destroy
// mtx lifecycle: plain and timed mutexes lock/unlock, trylock reports busy,
// timedlock times out with thrd_timedout on a past deadline while the mutex
// is held, and succeeds with a future deadline once it is free.
// ORACLE: any
#include <threads.h>
#include <time.h>

static mtx_t plain, timed;

int main(void)
{
    if (mtx_init(&plain, mtx_plain) != thrd_success)
        return 1;
    if (mtx_init(&timed, mtx_timed) != thrd_success)
        return 2;

    if (mtx_lock(&plain) != thrd_success)
        return 3;
    if (mtx_trylock(&plain) != thrd_busy)
        return 4;                           /* non-recursive: busy */
    if (mtx_unlock(&plain) != thrd_success)
        return 5;

    struct timespec dl;
    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec -= 20 * 1000000L;            /* 20 ms ago */
    if (dl.tv_nsec < 0) { dl.tv_nsec += 1000000000L; dl.tv_sec--; }
    if (mtx_lock(&timed) != thrd_success)
        return 6;                           /* hold it: the next call must wait */
    if (mtx_timedlock(&timed, &dl) != thrd_timedout)
        return 6;                           /* past deadline while held */
    if (mtx_unlock(&timed) != thrd_success)
        return 6;

    timespec_get(&dl, TIME_UTC);
    dl.tv_nsec += 500 * 1000000L;
    if (dl.tv_nsec >= 1000000000L) { dl.tv_nsec -= 1000000000L; dl.tv_sec++; }
    if (mtx_timedlock(&timed, &dl) != thrd_success)
        return 7;
    if (mtx_unlock(&timed) != thrd_success)
        return 8;

    mtx_destroy(&plain);
    mtx_destroy(&timed);
    return 0;
}

// FEATURES: libc.threads.thrd_sleep libc.threads.thrd_create libc.threads.thrd_join
// thrd_sleep sleeps for the requested duration and returns 0; a zero
// duration returns 0 immediately.
// ORACLE: any
#include <threads.h>
#include <time.h>

int main(void)
{
    /* zero duration: returns immediately */
    struct timespec z = { 0, 0 };
    if (thrd_sleep(&z, 0) != 0)
        return 1;

    /* 5 ms: returns 0 (full sleep) */
    struct timespec d = { 0, 5 * 1000 * 1000 };
    struct timespec r = { 0, 0 };
    if (thrd_sleep(&d, &r) != 0)
        return 2;
    return 0;
}

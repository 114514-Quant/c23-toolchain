// FEATURES: libc.threads.thrd_sleep
/* rv07 — PH2-TEST-C11 / c11_threads.c: thrd_sleep returns -1 on ordinary
 * failure instead of a value < -1.
 *
 * C23 §7.29.6.1p4 (C11 §7.26.6.1p4): thrd_sleep returns 0 if the full
 * interval elapsed, -1 if interrupted by a signal, and a value LESS THAN -1
 * if the call fails.  glibc's thrd_sleep maps nanosleep errors other than
 * EINTR to -2.  c11_threads.c returns -1 for every non-EINTR error, so a
 * caller cannot distinguish "interrupted" from "invalid argument".
 *
 * Deterministic: tv_nsec = -1 makes nanosleep fail with EINVAL immediately,
 * no sleeping involved.  Expect r < -1 (glibc gives -2); c23cc gives -1.
 */
#include <stdio.h>

struct timespec { long tv_sec; long tv_nsec; };
extern int thrd_sleep(const struct timespec *, struct timespec *);

int main(void)
{
    struct timespec bad = { 0, -1 };
    int r = thrd_sleep(&bad, 0);

    if (r >= -1) {
        printf("thrd_sleep(EINVAL) returned %d, expected < -1\n", r);
        return 1;
    }
    return 0;
}

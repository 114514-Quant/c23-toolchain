/* t01_sleep_eintr.c — PH2-REV-LIBC defect repro (PH2-POSIX-UNISTD).
 *
 * POSIX (2.9.2 / sleep(3)): when sleep() is interrupted by a signal whose
 * handler returns, it must return the number of UNSLEPT seconds.
 * glibc: alarm(1); sleep(5) -> returns 4 after ~1s.
 * Current libc (libc/src/posix/unistd/unistd_proc.c) loops nanosleep with
 * the remainder and returns 0, so the caller cannot tell it was interrupted.
 */
// FEATURES: libc.unistd.sleep libc.unistd.alarm
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern unsigned int sleep(unsigned int);
extern unsigned int alarm(unsigned int);
extern void (*signal(int, void (*)(int)))(int);

static volatile int fired;

static void handler(int sig) { (void)sig; fired = 1; }

int main(void) {
    signal(14, handler); /* SIGALRM */
    alarm(1);
    unsigned r = sleep(5);
    if (!fired)
        return 2; /* handler never ran */
    /* glibc returns the unslept seconds (4; allow 3..4 for jitter).
     * Current libc returns 0. */
    if (r < 3 || r > 4)
        return 1;
    return 0;
}

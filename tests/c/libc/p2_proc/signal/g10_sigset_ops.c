// FEATURES: libc.signal_posix.sigemptyset libc.signal_posix.sigfillset libc.signal_posix.sigaddset libc.signal_posix.sigdelset libc.signal_posix.sigismember libc.signal_posix.sigset_t
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

int main(void) {
    sigset_t s;
    if (sigemptyset(&s) != 0)
        return 1;
    if (sigismember(&s, SIGINT) || sigismember(&s, SIGKILL))
        return 2;
    if (sigaddset(&s, SIGINT) != 0 || !sigismember(&s, SIGINT))
        return 3;
    if (sigismember(&s, SIGKILL))
        return 4;
    if (sigdelset(&s, SIGINT) != 0 || sigismember(&s, SIGINT))
        return 5;
    if (sigfillset(&s) != 0)
        return 6;
    /* sigfillset covers every standard signal 1..31. glibc additionally
     * reserves the NPTL-internal signals 32/33 (SIGCANCEL/SIGSETXID) and its
     * sigfillset leaves them out, so only the standard range is required. */
    for (int sig = 1; sig <= 31; sig++)
        if (!sigismember(&s, sig))
            return 7;

    /* out-of-range signal numbers are rejected with -1 */
    if (sigaddset(&s, 0) != -1 || sigaddset(&s, -3) != -1)
        return 8;
    if (sigaddset(&s, 65) != -1 || sigdelset(&s, 100) != -1)
        return 9;
    if (sigismember(&s, 0) != -1 || sigismember(&s, 65) != -1)
        return 10;
    return 0;
}

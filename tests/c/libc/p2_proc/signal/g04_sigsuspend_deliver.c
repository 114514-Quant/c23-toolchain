// FEATURES: libc.signal_posix.sigsuspend libc.signal_posix.sigprocmask libc.signal_posix.sigpending libc.signal_posix.SIG_BLOCK libc.signal_posix.SIGUSR1
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>

static volatile sig_atomic_t got = -1;

static void handler(int sig) { got = sig; }

int main(void) {
    struct sigaction sa;
    sigset_t block, empty, pend;

    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, 0) != 0)
        return 1;

    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &block, (sigset_t *)0) != 0)
        return 2;
    raise(SIGUSR1); /* pending while blocked */
    if (got != -1)
        return 3;
    if (sigpending(&pend) != 0 || !sigismember(&pend, SIGUSR1))
        return 4;

    /* sigsuspend installs the empty mask: the pending USR1 is delivered
     * immediately, the handler runs, and the call returns -1/EINTR. */
    sigemptyset(&empty);
    int r = sigsuspend(&empty);
    if (r != -1)
        return 5;
    if (errno != EINTR)
        return 6;
    if (got != SIGUSR1)
        return 7;

    /* the original mask (USR1 blocked) is restored on return, and the
     * signal is no longer pending */
    if (sigpending(&pend) != 0 || sigismember(&pend, SIGUSR1))
        return 8;
    raise(SIGUSR1); /* blocked again: must not be delivered */
    if (got != SIGUSR1)
        return 9;
    return 0;
}

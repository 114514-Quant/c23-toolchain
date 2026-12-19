// FEATURES: libc.signal_posix.sigaction libc.signal_posix.sigprocmask libc.signal_posix.sigpending libc.signal_posix.sigismember libc.signal_posix.SIG_BLOCK libc.signal_posix.SIG_SETMASK libc.signal_posix.SIGUSR1
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

static volatile sig_atomic_t got = -1;

static void handler(int sig) { got = sig; }

int main(void) {
    struct sigaction sa;
    sigset_t block, old, pend;

    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, (struct sigaction *)0) != 0)
        return 1;

    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &block, &old) != 0)
        return 2;
    raise(SIGUSR1); /* blocked: pending, not delivered */
    if (got != -1)
        return 3;
    if (sigpending(&pend) != 0)
        return 4;
    if (!sigismember(&pend, SIGUSR1))
        return 5;
    /* unblocking delivers the pending signal */
    if (sigprocmask(SIG_SETMASK, &old, (sigset_t *)0) != 0)
        return 6;
    if (got != SIGUSR1)
        return 7;
    if (sigpending(&pend) != 0)
        return 8;
    if (sigismember(&pend, SIGUSR1))
        return 9; /* delivered: no longer pending */
    return 0;
}

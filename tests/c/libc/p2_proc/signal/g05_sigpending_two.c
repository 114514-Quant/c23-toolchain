// FEATURES: libc.signal_posix.sigaction libc.signal_posix.sigprocmask libc.signal_posix.sigpending libc.signal_posix.sigdelset libc.signal_posix.sigemptyset libc.signal_posix.sigaddset libc.signal_posix.SIG_BLOCK libc.signal_posix.SIG_SETMASK libc.signal_posix.SIG_UNBLOCK libc.signal_posix.SIGUSR1 libc.signal_posix.SIGUSR2
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

static volatile sig_atomic_t got1 = -1, got2 = -1;

static void h1(int sig) { got1 = sig; }
static void h2(int sig) { got2 = sig; }

int main(void) {
    struct sigaction sa1, sa2;
    sigset_t block, m, pend;

    sa1.sa_handler = h1;
    sigemptyset(&sa1.sa_mask);
    sa1.sa_flags = 0;
    sa2.sa_handler = h2;
    sa2.sa_mask = sa1.sa_mask;
    sa2.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa1, 0) != 0 || sigaction(SIGUSR2, &sa2, 0) != 0)
        return 1;

    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    sigaddset(&block, SIGUSR2);
    if (sigprocmask(SIG_BLOCK, &block, (sigset_t *)0) != 0)
        return 2;
    raise(SIGUSR1);
    raise(SIGUSR2);
    if (got1 != -1 || got2 != -1)
        return 3; /* both blocked: neither handler has run */
    sigset_t pend0;
    if (sigpending(&pend0) != 0)
        return 4;
    if (!sigismember(&pend0, SIGUSR1) || !sigismember(&pend0, SIGUSR2))
        return 5; /* both are pending */

    /* Unblock USR1 only: copy the blocked set and delete USR1 from it,
     * leaving {USR2} blocked. The pending USR1 is delivered; USR2 stays
     * pending and is never delivered while blocked. */
    m = block;
    sigdelset(&m, SIGUSR1);
    if (sigprocmask(SIG_SETMASK, &m, (sigset_t *)0) != 0)
        return 6;
    if (got1 != SIGUSR1)
        return 7; /* the unblocked pending USR1 must be delivered */
    if (got2 != -1)
        return 8; /* USR2 is still blocked: its handler must not have run */

    /* USR1 is no longer pending; USR2 still is */
    if (sigpending(&pend) != 0)
        return 9;
    if (sigismember(&pend, SIGUSR1) || !sigismember(&pend, SIGUSR2))
        return 10;

    /* Unblock USR2: the pending USR2 is delivered too */
    sigemptyset(&m);
    sigaddset(&m, SIGUSR2);
    if (sigprocmask(SIG_UNBLOCK, &m, (sigset_t *)0) != 0)
        return 11;
    if (got2 != SIGUSR2)
        return 12;
    return 0;
}

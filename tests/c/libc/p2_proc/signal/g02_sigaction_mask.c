// FEATURES: libc.signal_posix.sigaction libc.signal_posix.struct_sigaction libc.signal_posix.sigemptyset libc.signal_posix.sigaddset libc.signal_posix.sigismember libc.signal_posix.sigprocmask libc.signal_posix.SIGUSR2
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

static volatile sig_atomic_t usr2_blocked_in_handler = -1;
static volatile sig_atomic_t got2 = -1;

static void h1(int sig) {
    (void)sig;
    sigset_t cur;
    sigprocmask(SIG_SETMASK, (sigset_t *)0, &cur);
    usr2_blocked_in_handler = sigismember(&cur, SIGUSR2);
}

static void h2(int sig) { got2 = sig; }

int main(void) {
    struct sigaction sa;
    sa.sa_handler = h1;
    sigemptyset(&sa.sa_mask);
    sigaddset(&sa.sa_mask, SIGUSR2); /* sa_mask blocks USR2 inside h1 */
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGUSR1, &sa, 0) != 0)
        return 1;
    raise(SIGUSR1);
    if (usr2_blocked_in_handler != 1)
        return 2; /* USR2 must be blocked while h1 runs */
    if (got2 != -1)
        return 3; /* USR2 was only blocked, never raised */
    /* the handler's mask is per-invocation: USR2 is not blocked now */
    sigset_t cur;
    sigprocmask(SIG_SETMASK, (sigset_t *)0, &cur);
    if (sigismember(&cur, SIGUSR2))
        return 4;
    return 0;
}

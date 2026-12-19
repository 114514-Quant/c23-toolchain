// FEATURES: libc.signal.signal libc.signal_posix.sigaction libc.signal_posix.struct_sigaction libc.signal_posix.SA_RESTART libc.signal_posix.SIGALRM
// MODE: run
#define _DEFAULT_SOURCE
#include <signal.h>

static volatile sig_atomic_t via_signal = -1;
static volatile sig_atomic_t via_action = -1;

static void h_signal(int sig) { via_signal = sig; }
static void h_action(int sig) { via_action = sig; }

int main(void) {
    /* signal() is implemented over sigaction(): a handler installed by
     * signal() is reported by sigaction(), and vice versa */
    if (signal(SIGALRM, h_signal) == SIG_ERR)
        return 1;
    struct sigaction old;
    if (sigaction(SIGALRM, (struct sigaction *)0, &old) != 0)
        return 2;
    if (old.sa_handler != h_signal)
        return 3;
    if (!(old.sa_flags & SA_RESTART))
        return 4; /* signal() uses BSD semantics: SA_RESTART is set */
    raise(SIGALRM);
    if (via_signal != SIGALRM)
        return 5;

    struct sigaction sa;
    sa.sa_handler = h_action;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGALRM, &sa, 0) != 0)
        return 6;
    if (signal(SIGALRM, SIG_IGN) == SIG_ERR)
        return 7;
    raise(SIGALRM);
    if (via_action != -1)
        return 8; /* ignored: the handler must not run */
    return 0;
}

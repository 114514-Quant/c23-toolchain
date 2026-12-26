// FEATURES: libc.signal_posix.sigaction libc.signal_posix.struct_sigaction libc.signal_posix.SA_RESTART libc.signal_posix.SIGUSR1
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

static volatile sig_atomic_t got = -1;

static void handler(int sig) { got = sig; }

int main(void) {
    struct sigaction sa, old;
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGUSR1, &sa, &old) != 0)
        return 1;
    if (old.sa_handler != SIG_DFL)
        return 2; /* the previous disposition of SIGUSR1 is SIG_DFL */
    raise(SIGUSR1);
    if (got != SIGUSR1)
        return 3;
    /* reinstalling reports the previous handler */
    if (sigaction(SIGUSR1, &sa, &old) != 0)
        return 4;
    if (old.sa_handler != handler)
        return 5;
    return 0;
}

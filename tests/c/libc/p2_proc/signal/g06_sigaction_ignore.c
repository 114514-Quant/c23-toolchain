// FEATURES: libc.signal_posix.sigaction libc.signal_posix.struct_sigaction libc.signal_posix.SIGUSR1
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>

static volatile sig_atomic_t got = -1;

static void handler(int sig) { got = sig; }

int main(void) {
    struct sigaction sa;
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGUSR1, &sa, 0) != 0)
        return 1;
    raise(SIGUSR1); /* ignored: nothing happens */
    if (got != -1)
        return 2;
    /* restore a handler and try again */
    sa.sa_handler = handler;
    if (sigaction(SIGUSR1, &sa, 0) != 0)
        return 3;
    raise(SIGUSR1);
    if (got != SIGUSR1)
        return 4;
    return 0;
}

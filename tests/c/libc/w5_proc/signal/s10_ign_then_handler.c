// FEATURES: libc.signal.signal libc.signal.raise libc.signal.SIG_IGN libc.signal.SIGTERM
// MODE: run
// EXIT: 0
#include <signal.h>

static volatile sig_atomic_t got = 0;

static void handler(int sig) { got = sig; }

int main(void) {
    if (signal(SIGTERM, SIG_IGN) == SIG_ERR) return 1;
    if (signal(SIGTERM, handler) != SIG_IGN) return 2;  /* previous is SIG_IGN */
    if (raise(SIGTERM) != 0) return 3;
    if (got != SIGTERM) return 4;
    return 0;
}

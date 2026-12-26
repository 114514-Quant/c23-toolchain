// FEATURES: libc.signal.signal libc.signal.raise libc.signal.sig_atomic_t libc.signal.SIGTERM
// EXIT: 0
// ORACLE: any
#include <signal.h>

static volatile sig_atomic_t got = 0;

static void handler(int sig) { got = sig; }

int main(void) {
    if (signal(SIGTERM, handler) == SIG_ERR) return 1;
    if (got != 0) return 2;
    if (raise(SIGTERM) != 0) return 3;
    if (got != SIGTERM) return 4;
    return 0;
}

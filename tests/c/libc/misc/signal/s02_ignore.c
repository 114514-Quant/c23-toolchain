// FEATURES: libc.signal.signal libc.signal.raise libc.signal.SIG_IGN libc.signal.SIGTERM
// EXIT: 0
// ORACLE: any
#include <signal.h>

static volatile sig_atomic_t got = 0;

static void handler(int sig) { got = sig; }

int main(void) {
    if (signal(SIGTERM, handler) == SIG_ERR) return 1;
    if (signal(SIGTERM, SIG_IGN) != handler) return 2;  /* previous handler returned */
    if (raise(SIGTERM) != 0) return 3;                  /* ignored: process survives */
    if (got != 0) return 4;
    if (raise(SIGTERM) != 0) return 5;
    if (got != 0) return 6;
    return 0;
}

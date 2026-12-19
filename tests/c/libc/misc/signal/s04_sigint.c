// FEATURES: libc.signal.signal libc.signal.raise libc.signal.sig_atomic_t libc.signal.SIGINT
// EXIT: 0
// ORACLE: any
#include <signal.h>

static volatile sig_atomic_t count = 0;

static void handler(int sig) {
    if (sig == SIGINT) count++;
    signal(SIGINT, handler); /* the disposition may be reset to SIG_DFL on delivery (7.14.1.1p3) */
}

int main(void) {
    if (signal(SIGINT, handler) == SIG_ERR) return 1;
    if (raise(SIGINT) != 0) return 2;
    if (raise(SIGINT) != 0) return 3;
    if (count != 2) return 4;
    return 0;
}

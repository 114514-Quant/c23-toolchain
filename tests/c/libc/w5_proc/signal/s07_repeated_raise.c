// FEATURES: libc.signal.signal libc.signal.raise libc.signal.sig_atomic_t libc.signal.SIGILL
// MODE: run
// EXIT: 0
#include <signal.h>

static volatile sig_atomic_t count = 0;

static void handler(int sig) {
    if (sig == SIGILL) count++;
    signal(SIGILL, handler);  /* the disposition may reset on delivery (7.14.1.1p3) */
}

int main(void) {
    if (signal(SIGILL, handler) == SIG_ERR) return 1;
    if (raise(SIGILL) != 0) return 2;
    if (raise(SIGILL) != 0) return 3;
    if (count != 2) return 4;
    return 0;
}

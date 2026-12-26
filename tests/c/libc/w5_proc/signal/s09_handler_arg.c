// FEATURES: libc.signal.signal libc.signal.raise libc.signal.sig_atomic_t libc.signal.SIGSEGV
// MODE: run
// EXIT: 0
#include <signal.h>

static volatile sig_atomic_t got = 0;

static void handler(int sig) { got = sig; }

int main(void) {
    if (signal(SIGSEGV, handler) == SIG_ERR) return 1;
    if (raise(SIGSEGV) != 0) return 2;
    if (got != SIGSEGV) return 3;   /* the handler receives its signal number */
    return 0;
}

// FEATURES: libc.signal.signal libc.signal.raise libc.signal.SIG_IGN libc.signal.SIGFPE
// MODE: run
// EXIT: 0
#include <signal.h>

int main(void) {
    if (signal(SIGFPE, SIG_IGN) == SIG_ERR) return 1;
    if (raise(SIGFPE) != 0) return 2;   /* ignored: the process survives */
    return 0;
}

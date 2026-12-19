// FEATURES: libc.signal.signal libc.signal.SIG_DFL libc.signal.SIG_ERR libc.signal.SIG_IGN libc.signal.SIGTERM
// EXIT: 0
// ORACLE: any
#include <signal.h>

static void handler(int sig) { (void)sig; }

int main(void) {
    /* fresh process: SIGTERM is at its default disposition */
    if (signal(SIGTERM, handler) != SIG_DFL) return 1;
    if (signal(SIGTERM, SIG_IGN) != handler) return 2;
    if (signal(SIGTERM, SIG_DFL) != SIG_IGN) return 3;
    if (signal(SIGTERM, handler) != SIG_DFL) return 4;
    if (signal(SIGTERM, SIG_DFL) != handler) return 5;
    /* SIG_ERR is a distinct error marker */
    if (SIG_ERR == SIG_DFL || SIG_ERR == SIG_IGN) return 6;
    if (SIG_DFL == SIG_IGN) return 7;
    return 0;
}

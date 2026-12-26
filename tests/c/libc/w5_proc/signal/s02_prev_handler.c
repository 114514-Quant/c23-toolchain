// FEATURES: libc.signal.signal libc.signal.SIG_DFL libc.signal.SIG_IGN libc.signal.SIGINT
// MODE: run
// EXIT: 0
#include <signal.h>

static void handler(int sig) { (void)sig; }

int main(void) {
    /* a fresh process starts SIGINT at its default disposition */
    if (signal(SIGINT, handler) != SIG_DFL) return 1;
    if (signal(SIGINT, SIG_IGN) != handler) return 2;
    if (signal(SIGINT, SIG_DFL) != SIG_IGN) return 3;
    if (signal(SIGINT, handler) != SIG_DFL) return 4;
    return 0;
}

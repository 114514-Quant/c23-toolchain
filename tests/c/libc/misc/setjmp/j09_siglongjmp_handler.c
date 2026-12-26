// FEATURES: libc.setjmp_posix.sigsetjmp libc.setjmp_posix.siglongjmp libc.signal.signal libc.signal.raise
// CFLAGS: -D_DEFAULT_SOURCE
// TIMEOUT: 15
// EXIT: 0
// ORACLE: any
// The classic pattern: a signal handler escapes via siglongjmp. With
// savemask = 1 the SIGUSR1 block the kernel installed for the handler is
// undone by the mask restore, so later SIGUSR1 delivery stays possible.
// A broken mask restore leaves SIGUSR1 blocked forever (or hangs here).
#include <setjmp.h>
#include <signal.h>

static sigjmp_buf env;
static volatile sig_atomic_t stage = 0;

static void handler(int sig) {
    stage = 2;
    siglongjmp(env, 1);
}

int main(void) {
    if (sigsetjmp(env, 1) == 0) {
        stage = 1;
        if (signal(SIGUSR1, handler) == SIG_ERR) return 1;
        raise(SIGUSR1);          /* handler siglongjmps back to sigsetjmp */
        return 2;                /* must not be reached */
    }
    if (stage != 2) return 3;
    sigset_t cur;
    if (sigemptyset(&cur) != 0) return 4;
    if (sigprocmask(SIG_BLOCK, 0, &cur) != 0) return 5;
    if (sigismember(&cur, SIGUSR1) != 0) return 6;   /* mask must be restored */
    return 0;
}

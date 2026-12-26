// FEATURES: libc.setjmp_posix.sigsetjmp libc.setjmp_posix.siglongjmp libc.setjmp_posix.sigjmp_buf
// CFLAGS: -D_DEFAULT_SOURCE
// EXIT: 0
// ORACLE: any
// sigsetjmp(env, 1) saves the signal mask; siglongjmp restores the mask that
// was in force at sigsetjmp time (POSIX; glibc __sigsetjmp behavior).
#include <setjmp.h>
#include <signal.h>

static sigjmp_buf env;

int main(void) {
    sigset_t block, orig, cur;
    if (sigemptyset(&block) != 0) return 1;
    if (sigaddset(&block, SIGUSR1) != 0) return 2;
    if (sigprocmask(SIG_BLOCK, &block, &orig) != 0) return 3;
    if (sigismember(&orig, SIGUSR1) != 0) return 4;  /* sanity: not blocked before */
    if (sigsetjmp(env, 1) == 0) {
        if (sigprocmask(SIG_SETMASK, &orig, 0) != 0) return 5;  /* unblock between */
        siglongjmp(env, 7);
        return 6;                       /* siglongjmp must not return here */
    }
    /* Second return: the mask captured at sigsetjmp time (SIGUSR1 blocked)
     * must be in force again. */
    if (sigprocmask(SIG_BLOCK, 0, &cur) != 0) return 7;
    if (sigismember(&cur, SIGUSR1) != 1) return 8;
    return 0;
}

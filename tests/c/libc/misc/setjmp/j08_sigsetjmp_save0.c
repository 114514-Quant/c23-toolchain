// FEATURES: libc.setjmp_posix.sigsetjmp libc.setjmp_posix.siglongjmp
// CFLAGS: -D_DEFAULT_SOURCE
// EXIT: 0
// ORACLE: any
// sigsetjmp(env, 0) does not save the mask: after siglongjmp the mask is
// whatever the intervening code left it at (glibc: siglongjmp does not
// restore; POSIX leaves it unspecified -- this pins our documented behavior).
#include <setjmp.h>
#include <signal.h>

static sigjmp_buf env;

int main(void) {
    sigset_t block, cur;
    if (sigemptyset(&block) != 0) return 1;
    if (sigaddset(&block, SIGUSR1) != 0) return 2;
    if (sigprocmask(SIG_BLOCK, &block, 0) != 0) return 3;
    if (sigsetjmp(env, 0) == 0) {
        if (sigprocmask(SIG_UNBLOCK, &block, 0) != 0) return 4;
        siglongjmp(env, 5);
        return 6;                       /* must not fall through */
    }
    /* savemask == 0: the intervening unblock must NOT be undone. */
    if (sigprocmask(SIG_BLOCK, 0, &cur) != 0) return 7;
    if (sigismember(&cur, SIGUSR1) != 0) return 8;
    return 0;
}

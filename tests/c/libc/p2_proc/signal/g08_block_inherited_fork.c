// FEATURES: libc.signal_posix.sigprocmask libc.signal_posix.SIG_BLOCK libc.signal_posix.SIGUSR1 libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    sigset_t block;
    sigemptyset(&block);
    sigaddset(&block, SIGUSR1);
    if (sigprocmask(SIG_BLOCK, &block, (sigset_t *)0) != 0)
        return 1;
    pid_t p = fork();
    if (p == 0) {
        /* the blocked mask is inherited across fork: the raised USR1 stays
         * pending and is never delivered (no handler is installed) */
        raise(SIGUSR1);
        sigset_t pend;
        sigpending(&pend);
        _Exit(sigismember(&pend, SIGUSR1) ? 7 : 1);
    }
    int st = 0;
    if (waitpid(p, &st, 0) != p)
        return 2;
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 7)
        return 3;
    return 0;
}

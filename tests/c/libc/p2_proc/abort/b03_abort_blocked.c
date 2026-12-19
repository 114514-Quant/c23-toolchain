// FEATURES: libc.stdlib.abort libc.signal_posix.sigprocmask libc.signal_posix.SIG_BLOCK libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

/* abort() must override blocking: it unblocks SIGABRT before raising. */
int main(void)
{
    sigset_t block;
    sigemptyset(&block);
    sigaddset(&block, SIGABRT);
    sigprocmask(SIG_BLOCK, &block, (sigset_t *)0);

    pid_t p = fork();
    if (p == 0)
        abort(); /* SIGABRT is blocked here; abort() unblocks it */
    int st = -1;
    if (wait(&st) != p)
        return 1;
    if (!WIFSIGNALED(st))
        return 2;
    if (WTERMSIG(st) != SIGABRT)
        return 3;
    return 0;
}

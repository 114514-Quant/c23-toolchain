// FEATURES: libc.stdlib.abort libc.signal.signal libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

/* abort() must override ignoring (POSIX 2.4.2): even with SIGABRT set to
 * SIG_IGN the process dies by SIGABRT. */
int main(void) {
    signal(SIGABRT, SIG_IGN);
    pid_t pid = fork();
    if (pid == 0)
        abort();
    int st = -1;
    if (wait(&st) != pid)
        return 1;
    if (!WIFSIGNALED(st))
        return 2;
    if (WTERMSIG(st) != SIGABRT)
        return 3;
    return 0;
}

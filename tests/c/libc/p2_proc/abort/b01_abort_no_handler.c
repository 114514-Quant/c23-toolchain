// FEATURES: libc.stdlib.abort libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

/* abort() with no SIGABRT handler: the child must die by SIGABRT (C23
 * 7.24.4.1), observed as WIFSIGNALED/WTERMSIG == SIGABRT by waitpid. */
int main(void) {
    pid_t p = fork();
    if (p == 0)
        abort();
    int st = -1;
    if (wait(&st) != p)
        return 1;
    if (!WIFSIGNALED(st))
        return 2; /* the old _Exit(134) simulation would fail here */
    if (WTERMSIG(st) != SIGABRT)
        return 3;
    return 0;
}

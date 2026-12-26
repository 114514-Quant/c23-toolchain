// FEATURES: libc.unistd.fork libc.sys_wait.wait libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.signal_posix.SIGKILL
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t p = fork();
    if (p == 0)
        raise(SIGKILL); /* unblockable, uncatchable: the child dies by signal */
    int st = -1;
    if (wait(&st) != p)
        return 1;
    if (!WIFSIGNALED(st))
        return 2;
    if (WTERMSIG(st) != SIGKILL)
        return 3;
    return 0;
}

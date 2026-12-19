// FEATURES: libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WNOHANG libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.signal_posix.SIGKILL
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t p = fork();
    if (p == 0) {
        /* run long enough that the parent's first WNOHANG poll sees 0 */
        volatile long i;
        for (i = 0; i < 1000000000L; i++)
            ;
        _Exit(0);
    }
    int st = -1;
    pid_t w = waitpid(p, &st, WNOHANG);
    if (w != 0)
        return 1; /* the child is still running: WNOHANG must report 0 */
    if (kill(p, SIGKILL) != 0)
        return 2;
    w = waitpid(p, &st, 0);
    if (w != p)
        return 3;
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGKILL)
        return 4;
    return 0;
}

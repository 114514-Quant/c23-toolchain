// FEATURES: libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WUNTRACED libc.sys_wait.WIFSTOPPED libc.sys_wait.WSTOPSIG libc.signal_posix.SIGSTOP libc.signal_posix.SIGKILL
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
        raise(SIGSTOP); /* stop ourselves; the parent reports it with WUNTRACED */
        raise(SIGKILL); /* only reached if someone continued us */
        _Exit(7);
    }
    int st = 0;
    if (waitpid(p, &st, WUNTRACED) != p)
        return 1;
    if (!WIFSTOPPED(st))
        return 2;
    if (WSTOPSIG(st) != SIGSTOP)
        return 3;
    /* a plain waitpid (no WUNTRACED) does not report the stopped child */
    if (waitpid(p, &st, WNOHANG) != 0)
        return 4;
    if (kill(p, SIGKILL) != 0)
        return 5;
    if (waitpid(p, &st, 0) != p)
        return 6;
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGKILL)
        return 7;
    return 0;
}

// FEATURES: libc.signal_posix.kill libc.signal_posix.SIGUSR2 libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED libc.signal_posix.SIGSTOP libc.signal_posix.SIGCONT
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

static volatile sig_atomic_t got = -1;

static void handler(int sig) { got = sig; }

int main(void) {
    pid_t p = fork();
    if (p == 0) {
        signal(SIGUSR2, handler);
        raise(SIGSTOP); /* stopped: tells the parent the handler is installed */
        _Exit(got == SIGUSR2 ? 5 : 1);
    }
    int st = 0;
    if (waitpid(p, &st, WUNTRACED) != p || !WIFSTOPPED(st))
        return 1;
    if (kill(p, SIGUSR2) != 0)
        return 2; /* pending while the child is stopped */
    if (kill(p, SIGCONT) != 0)
        return 3; /* continue: the pending USR2 is delivered */
    if (waitpid(p, &st, 0) != p)
        return 4;
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 5)
        return 5;
    return 0;
}

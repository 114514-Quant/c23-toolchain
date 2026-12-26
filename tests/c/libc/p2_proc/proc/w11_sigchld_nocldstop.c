// FEATURES: libc.signal_posix.sigaction libc.signal_posix.SIGCHLD libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.signal_posix.SIGSTOP libc.signal_posix.SIGKILL
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

static volatile sig_atomic_t chld_got = 0;

static void on_chld(int sig) { chld_got = 1; (void)sig; }

int main(void) {
    struct sigaction sa;
    sa.sa_handler = on_chld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_NOCLDSTOP; /* no SIGCHLD when the child stops */
    if (sigaction(SIGCHLD, &sa, 0) != 0)
        return 1;
    pid_t p = fork();
    if (p == 0) {
        raise(SIGSTOP);
        _Exit(0);
    }
    int st = 0;
    if (waitpid(p, &st, WUNTRACED) != p)
        return 2;
    if (!WIFSTOPPED(st))
        return 3;
    if (chld_got != 0)
        return 4; /* SA_NOCLDSTOP: stopping must not raise SIGCHLD */
    if (kill(p, SIGKILL) != 0)
        return 5;
    if (waitpid(p, &st, 0) != p)
        return 6;
    if (!WIFSIGNALED(st) || WTERMSIG(st) != SIGKILL)
        return 7;
    return 0;
}

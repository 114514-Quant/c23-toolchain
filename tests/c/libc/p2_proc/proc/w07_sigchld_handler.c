// FEATURES: libc.signal_posix.sigaction libc.signal_posix.SA_RESTART libc.signal_posix.SIGCHLD libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WEXITSTATUS
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

static volatile sig_atomic_t got = -1;

static void on_chld(int sig) { got = sig; }

int main(void) {
    struct sigaction sa;
    sa.sa_handler = on_chld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    if (sigaction(SIGCHLD, &sa, 0) != 0)
        return 1;
    pid_t p = fork();
    if (p == 0)
        _Exit(7);
    int st = 0;
    if (waitpid(p, &st, 0) != p)
        return 2;
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 7)
        return 3;
    if (got != SIGCHLD)
        return 4; /* the handler must have run before the reap */
    return 0;
}

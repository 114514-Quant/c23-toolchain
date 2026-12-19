// FEATURES: libc.stdlib.abort libc.signal.signal libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

static void swallow(int sig) { (void)sig; /* return: abort must re-raise */ }

/* A SIGABRT handler that returns does not stop abort(): the disposition is
 * reset to SIG_DFL and the signal is raised again, so the child still dies
 * by SIGABRT. */
int main(void) {
    pid_t p = fork();
    if (p == 0) {
        signal(SIGABRT, swallow);
        abort();
    }
    int st = -1;
    if (wait(&st) != p)
        return 1;
    if (!WIFSIGNALED(st))
        return 2;
    if (WTERMSIG(st) != SIGABRT)
        return 3;
    return 0;
}

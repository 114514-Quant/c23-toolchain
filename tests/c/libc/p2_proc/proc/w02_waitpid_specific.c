// FEATURES: libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t a = fork();
    if (a == 0)
        _Exit(10);
    pid_t b = fork();
    if (b == 0)
        _Exit(20);
    if (a <= 0 || b <= 0 || a == b)
        return 1;
    int st = -1;
    /* waitpid can pick a specific child: reap b first, then a. */
    if (waitpid(b, &st, 0) != b || !WIFEXITED(st) || WEXITSTATUS(st) != 20)
        return 2;
    if (waitpid(a, &st, 0) != a || !WIFEXITED(st) || WEXITSTATUS(st) != 10)
        return 3;
    /* nothing left to reap */
    if (waitpid(-1, &st, 0) != -1)
        return 4;
    return 0;
}

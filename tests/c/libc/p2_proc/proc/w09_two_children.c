// FEATURES: libc.unistd.fork libc.sys_wait.wait libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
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
    int st, got_a = 0, got_b = 0;
    for (int i = 0; i < 2; i++) {
        pid_t w = wait(&st);
        if (w == a)
            got_a = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
        else if (w == b)
            got_b = WIFEXITED(st) ? WEXITSTATUS(st) : -1;
        else
            return 1; /* reaped a stranger */
    }
    if (got_a != 10 || got_b != 20)
        return 2;
    return 0;
}

// FEATURES: libc.unistd.fork libc.sys_wait.wait libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t p = fork();
    if (p == 0)
        _Exit(42); /* child */
    if (p <= 0)
        return 1; /* fork failed or ran in the child */
    int st = -1;
    pid_t w = wait(&st);
    if (w != p)
        return 2;
    if (!WIFEXITED(st))
        return 3;
    if (WEXITSTATUS(st) != 42)
        return 4;
    return 0;
}

// FEATURES: libc.unistd.fork libc.sys_wait.waitpid libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t p = fork();
    if (p == 0)
        _Exit(5);
    if (p <= 0)
        return 1;
    int st = 0;
    /* pid 0 means "any child in my process group": our child qualifies */
    pid_t w = waitpid(0, &st, 0);
    if (w != p)
        return 2;
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 5)
        return 3;
    return 0;
}

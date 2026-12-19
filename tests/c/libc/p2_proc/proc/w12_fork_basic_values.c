// FEATURES: libc.unistd.fork libc.sys_wait.waitpid libc.sys_types.pid_t
// MODE: run
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <sys/wait.h>

extern pid_t fork(void);

int main(void) {
    pid_t p = fork();
    if (p == 0)
        _Exit(0); /* the child sees 0 */
    if (p <= 0)
        return 1; /* the parent sees the child's positive pid */
    int st = -1;
    if (waitpid(p, &st, 0) != p)
        return 2; /* waitpid returns the pid it reaped */
    if (st != 0)
        return 3;
    return 0;
}

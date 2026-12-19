// FEATURES: libc.sys_wait.wait libc.sys_wait.waitpid
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <sys/wait.h>

int main(void) {
    int st = 0;
    /* no children were ever forked: wait fails with ECHILD */
    if (wait(&st) != -1)
        return 1;
    if (errno != ECHILD)
        return 2;
    if (waitpid(-1, &st, 0) != -1)
        return 3;
    if (errno != ECHILD)
        return 4;
    return 0;
}

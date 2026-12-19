// FEATURES: libc.stdlib.system libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.signal_posix.SIGKILL
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdlib.h>
#include <sys/wait.h>

int main(void) {
    /* the shell kills itself with SIGKILL: system() must return the raw
     * wait status, decoded here as death by signal */
    int st = system("kill -9 $$");
    if (!WIFSIGNALED(st))
        return 1;
    if (WTERMSIG(st) != SIGKILL)
        return 2;
    return 0;
}

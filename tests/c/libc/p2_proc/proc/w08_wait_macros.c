// FEATURES: libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFSIGNALED libc.sys_wait.WTERMSIG libc.sys_wait.WIFSTOPPED libc.sys_wait.WSTOPSIG
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <sys/wait.h>

int main(void) {
    /* synthetic wait statuses in the Linux encoding */
    if (!WIFEXITED(0x0000) || WEXITSTATUS(0x0000) != 0)
        return 1;
    if (!WIFEXITED(0x0200) || WEXITSTATUS(0x0200) != 2)
        return 2;
    if (WIFEXITED(0x0009) || !WIFSIGNALED(0x0009) || WTERMSIG(0x0009) != 9)
        return 3;
    if (!WIFSIGNALED(0x0086) || WTERMSIG(0x0086) != 6)
        return 4;
    if (!WIFSTOPPED(0x1700 | 0x7f) || WSTOPSIG(0x1700 | 0x7f) != 0x17)
        return 5;
    if (WIFSIGNALED(0x1700 | 0x7f) || WIFEXITED(0x1700 | 0x7f))
        return 6;
    if (!WIFCONTINUED(0xffff))
        return 7;
    if (WIFCONTINUED(0x0000) || WIFCONTINUED(0x0009))
        return 8;
    return 0;
}

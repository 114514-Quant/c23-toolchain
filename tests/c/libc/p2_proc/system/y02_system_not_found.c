// FEATURES: libc.stdlib.system libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <sys/wait.h>

int main(void) {
    /* a command the shell cannot find: sh reports 127 */
    int st = system("nonexistent-command-xyz-lean-c23");
    if (!WIFEXITED(st))
        return 1;
    if (WEXITSTATUS(st) != 127)
        return 2;
    return 0;
}

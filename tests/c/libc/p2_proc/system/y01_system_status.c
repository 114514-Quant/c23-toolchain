// FEATURES: libc.stdlib.system libc.sys_wait.WEXITSTATUS libc.sys_wait.WIFEXITED
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <sys/wait.h>

int main(void) {
    int st = system("true");
    if (!WIFEXITED(st))
        return 1;
    if (WEXITSTATUS(st) != 0)
        return 2;
    st = system("exit 3");
    if (!WIFEXITED(st) || WEXITSTATUS(st) != 3)
        return 3;
    return 0;
}

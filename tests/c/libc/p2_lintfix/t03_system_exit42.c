// t03_system_exit42: system() returns the raw wait status of the shell;
// "exit 42" must decode to exit status 42.
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.stdlib.system libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS
#include <stdlib.h>
#include <sys/wait.h>

int main(void)
{
    int st = system("exit 42");
    if (!WIFEXITED(st))
        return 1;
    if (WEXITSTATUS(st) != 42)
        return 2;
    return 0;
}

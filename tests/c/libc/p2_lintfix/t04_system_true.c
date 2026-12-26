// t04_system_true: system("true") exits 0 and getenv of a variable that is
// not set returns NULL (both symbols from the same translation units that
// used to collide).
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
// FEATURES: libc.stdlib.getenv libc.stdlib.system libc.sys_wait.WIFEXITED libc.sys_wait.WEXITSTATUS
#include <stdlib.h>
#include <sys/wait.h>

int main(void)
{
    if (getenv("LEAN_C23_NO_SUCH_VARIABLE_XYZ") != NULL)
        return 1;
    int st = system("true");
    if (!WIFEXITED(st))
        return 2;
    if (WEXITSTATUS(st) != 0)
        return 3;
    return 0;
}

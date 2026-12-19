// t01_getenv_system: getenv() and system() used together (the link failure
// repro of PH2-FIX-LIBC-SMALL: the phase-1 system stub in env.c made any
// program calling both fail with "multiple definition of `system'").
// FEATURES: libc.stdlib.getenv libc.stdlib.system
#include <stdlib.h>

int main(void)
{
    const char *p = getenv("PATH");
    if (p == NULL)
        return 1;
    if (p[0] == '\0')
        return 2;
    int st = system("exit 3");
    if (st < 0)
        return 3;
    if ((st >> 8) != 3)
        return 4;
    return 0;
}

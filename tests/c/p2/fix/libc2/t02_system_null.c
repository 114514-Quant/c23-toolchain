// t02_system_null: system(NULL) reports whether a command processor is
// available; /bin/sh exists on this platform, so it must be nonzero.
// EXIT: 0
// FEATURES: libc.stdlib.system
#include <stdlib.h>

int main(void)
{
    if (system(NULL) == 0)
        return 1;
    return 0;
}

// FEATURES: libc.stdlib.exit libc.stdlib.atexit
// MODE: run
// EXIT: 42
// ORACLE: any
/* exit(status) terminates with that status; handlers still run. */
#include <stdlib.h>

static int ran;

static void h(void) { ran = 1; }

int main(void)
{
    if (atexit(h) != 0)
        return 1;
    exit(42);
}

// FEATURES: libc.stdlib.quick_exit libc.stdlib.at_quick_exit libc.stdlib.atexit libc.stdlib._Exit
// MODE: run
// EXIT: 0
// ORACLE: any
/* quick_exit must not run handlers registered with atexit. */
#include <stdlib.h>

static int atexit_ran;

static void a(void) { atexit_ran = 1; }

static void q(void)
{
    if (atexit_ran)
        _Exit(1);
}

int main(void)
{
    if (atexit(a) != 0)
        return 10;
    if (at_quick_exit(q) != 0)
        return 11;
    quick_exit(0);
}

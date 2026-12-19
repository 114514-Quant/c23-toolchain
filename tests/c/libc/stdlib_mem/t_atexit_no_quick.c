// FEATURES: libc.stdlib.exit libc.stdlib.atexit libc.stdlib.at_quick_exit libc.stdlib._Exit
// MODE: run
// EXIT: 0
// ORACLE: any
/* exit must not run handlers registered with at_quick_exit. */
#include <stdlib.h>

static int quick_ran;

static void q(void) { quick_ran = 1; }

static void a(void)
{
    if (quick_ran)
        _Exit(1);
}

int main(void)
{
    if (at_quick_exit(q) != 0)
        return 10;
    if (atexit(a) != 0)
        return 11;
    exit(0);
}

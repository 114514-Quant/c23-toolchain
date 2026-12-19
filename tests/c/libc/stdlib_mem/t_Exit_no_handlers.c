// FEATURES: libc.stdlib._Exit libc.stdlib.atexit
// MODE: run
// EXIT: 43
// ORACLE: any
/* _Exit terminates immediately: atexit handlers must NOT run.
 * If the handler ran, the exit status would change to 1. */
#include <stdlib.h>

static void bad(void) { _Exit(1); }

int main(void)
{
    if (atexit(bad) != 0)
        return 2;
    _Exit(43);
}

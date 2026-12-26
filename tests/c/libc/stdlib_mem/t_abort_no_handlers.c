// FEATURES: libc.stdlib.abort libc.stdlib.atexit
// MODE: run
// EXIT: -6
// ORACLE: any
/* abort terminates the process abnormally (SIGABRT, observed by the runner
 * as exit status -6) and must not run atexit handlers.  If the handler ran,
 * the status would be 0 instead of a signal death. */
#include <stdlib.h>

static void bad(void) { _Exit(0); }

int main(void)
{
    if (atexit(bad) != 0)
        return 1;
    abort();
    return 2; /* unreachable if abort works */
}

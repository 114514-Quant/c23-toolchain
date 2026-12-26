// FEATURES: libc.stdlib.quick_exit libc.stdlib.atexit
// MODE: run
// EXIT: 0
#include <stdlib.h>

/* quick_exit must NOT run atexit handlers (C23 7.22.4.3p2, 7.22.4.4p2). */
static void atexit_fn(void) { _Exit(9); }

int main(void) {
    if (atexit(atexit_fn) != 0) return 10;
    quick_exit(0);
    return 4;                       /* not reached */
}

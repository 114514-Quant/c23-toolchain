// FEATURES: libc.stdlib.exit libc.stdlib.atexit
// MODE: run
// EXIT: 0
#include <stdlib.h>

static int n = 0;

static void h1(void) { if (n != 1) _Exit(1); n++; }
static void h2(void) { if (n != 0) _Exit(2); n++; }

static void leave(void) { exit(0); }

int main(void) {
    if (atexit(h1) != 0) return 10;
    if (atexit(h2) != 0) return 11;
    leave();                        /* exit() works from any function */
    return 3;                       /* not reached */
}

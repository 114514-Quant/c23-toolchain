// FEATURES: libc.stdlib.atexit libc.stdlib.exit
// MODE: run
// EXIT: 0
#include <stdlib.h>

static int count = 0;

static void bump(void) { count++; }
static void check(void) { if (count != 31) _Exit(1); }

int main(void) {
    int i;
    if (atexit(check) != 0) return 10;
    for (i = 0; i < 31; i++)
        if (atexit(bump) != 0) return 11;
    return 0;                       /* check() runs last and validates count */
}

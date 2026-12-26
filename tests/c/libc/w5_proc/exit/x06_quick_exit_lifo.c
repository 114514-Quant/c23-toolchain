// FEATURES: libc.stdlib.quick_exit libc.stdlib.at_quick_exit
// MODE: run
// EXIT: 0
#include <stdlib.h>

/* at_quick_exit handlers run LIFO on quick_exit (C23 7.22.4.3). */
static int n = 0;

static void q1(void) { if (n != 2) _Exit(1); n++; }
static void q2(void) { if (n != 1) _Exit(2); n++; }
static void q3(void) { if (n != 0) _Exit(3); n++; }

int main(void) {
    if (at_quick_exit(q1) != 0) return 10;
    if (at_quick_exit(q2) != 0) return 11;
    if (at_quick_exit(q3) != 0) return 12;
    quick_exit(0);
    return 4;                       /* not reached */
}

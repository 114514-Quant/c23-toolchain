// FEATURES: libc.stdlib.quick_exit libc.stdlib.at_quick_exit libc.stdlib._Exit
// MODE: run
// EXIT: 44
// ORACLE: any
/* quick_exit runs at_quick_exit handlers in reverse order, then terminates
 * with the given status. */
#include <stdlib.h>

static int order[3];
static int idx;

static void q1(void) { order[idx++] = 1; }
static void q2(void) { order[idx++] = 2; }
static void q3(void) { order[idx++] = 3; }

static void check(void)
{
    if (idx != 3 || order[0] != 3 || order[1] != 2 || order[2] != 1)
        _Exit(1);
}

int main(void)
{
    if (at_quick_exit(check) != 0)
        return 10;
    if (at_quick_exit(q1) != 0)
        return 11;
    if (at_quick_exit(q2) != 0)
        return 12;
    if (at_quick_exit(q3) != 0)
        return 13;
    quick_exit(44);
}

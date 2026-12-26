// FEATURES: libc.stdlib.atexit libc.stdlib.exit libc.stdlib._Exit
// MODE: run
// EXIT: 0
// ORACLE: any
/* atexit handlers run in reverse order of registration (LIFO).
 * The checker is registered first, so it runs last and sees all records;
 * on wrong order it terminates with a nonzero status. */
#include <stdlib.h>

static int order[3];
static int idx;

static void h1(void) { order[idx++] = 1; }
static void h2(void) { order[idx++] = 2; }
static void h3(void) { order[idx++] = 3; }

static void check(void)
{
    if (idx != 3 || order[0] != 3 || order[1] != 2 || order[2] != 1)
        _Exit(1);
}

int main(void)
{
    if (atexit(check) != 0)
        return 10;
    if (atexit(h1) != 0)
        return 11;
    if (atexit(h2) != 0)
        return 12;
    if (atexit(h3) != 0)
        return 13;
    exit(0);
}

// FEATURES: libc.stdlib.atexit libc.stdlib.exit libc.stdlib._Exit
// MODE: run
// EXIT: 0
// ORACLE: any
/* Five handlers run in exact reverse registration order. */
#include <stdlib.h>

static int order[5];
static int idx;

static void h1(void) { order[idx++] = 1; }
static void h2(void) { order[idx++] = 2; }
static void h3(void) { order[idx++] = 3; }
static void h4(void) { order[idx++] = 4; }
static void h5(void) { order[idx++] = 5; }

static void check(void)
{
    if (idx != 5)
        _Exit(1);
    for (int i = 0; i < 5; i++)
        if (order[i] != 5 - i)
            _Exit(2 + i);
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
    if (atexit(h4) != 0)
        return 14;
    if (atexit(h5) != 0)
        return 15;
    exit(0);
}

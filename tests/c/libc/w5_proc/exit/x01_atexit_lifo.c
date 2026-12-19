// FEATURES: libc.stdlib.atexit libc.stdlib.exit
// MODE: run
// EXIT: 0
#include <stdlib.h>

/* atexit handlers run in reverse registration order (C23 7.22.4.2p1-2). */
static int n = 0;

static void first(void)  { if (n != 2) _Exit(1); n++; }
static void second(void) { if (n != 1) _Exit(2); n++; }
static void third(void)  { if (n != 0) _Exit(3); n++; }

int main(void) {
    if (atexit(first) != 0) return 10;
    if (atexit(second) != 0) return 11;
    if (atexit(third) != 0) return 12;
    if (n != 0) return 13;          /* nothing runs before termination */
    return 0;                       /* handlers run after main returns */
}

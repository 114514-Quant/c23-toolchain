// FEATURES: libc.stdlib._Exit libc.stdlib.atexit
// MODE: run
// EXIT: 7
#include <stdlib.h>

/* _Exit terminates without running atexit handlers or flushing streams
   (C23 7.22.4.4p2-3). */
static void atexit_fn(void) { _Exit(9); }

int main(void) {
    if (atexit(atexit_fn) != 0) return 10;
    _Exit(7);
}

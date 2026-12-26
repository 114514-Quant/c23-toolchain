// FEATURES: libc.stdlib.system
// MODE: run
// EXIT: 0
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>

int main(void) {
    /* system(NULL) reports whether a command processor is available:
     * /bin/sh exists on this platform, so the answer is nonzero */
    if (system(NULL) == 0)
        return 1;
    return 0;
}

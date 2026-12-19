// FEATURES: libc.stdlib.exit
// MODE: run
// EXIT: 42
#include <stdlib.h>

static void leave(void) { exit(42); }

int main(void) {
    leave();
    return 0;
}

// FEATURES: libc.stdlib.exit
// MODE: run
// EXIT: 0
#include <stdio.h>

/* returning from main is equivalent to exit() and flushes the streams */
int main(void) {
    printf("main-return\n");
    return 0;
}

// FEATURES: libc.stdlib.exit
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <stdlib.h>

/* exit() must flush all open output streams (C23 7.23.3p3). */
int main(void) {
    printf("exit-flush\n");
    exit(0);
}

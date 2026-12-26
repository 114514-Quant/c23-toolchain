// FEATURES: libc.stdlib.EXIT_SUCCESS libc.stdlib.EXIT_FAILURE
// MODE: run
// EXIT: 0
#include <stdlib.h>

int main(void) {
    if (EXIT_SUCCESS != 0) return 1;
    if (EXIT_FAILURE == 0) return 2;
    if (EXIT_SUCCESS == EXIT_FAILURE) return 3;
    return EXIT_SUCCESS;
}

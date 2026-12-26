// FEATURES: libc.stdlib.getenv
// MODE: run
// EXIT: 0
#include <stdlib.h>

int main(void) {
    /* a name that is certainly not in the environment */
    if (getenv("W5_PROC_NO_SUCH_VARIABLE_9Q3Z") != 0) return 1;
    return 0;
}

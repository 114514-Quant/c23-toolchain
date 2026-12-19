// FEATURES: libc.stdlib.quick_exit
// MODE: run
// EXIT: 33
#include <stdlib.h>

int main(void) {
    quick_exit(33);
    return 0;
}

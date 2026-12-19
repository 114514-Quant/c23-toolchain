// FEATURES: libc.errno.errno
// MODE: run
// EXIT: 0
#include <errno.h>

/* errno is zero at program startup (C23 7.5p3). */
int main(void) {
    if (errno != 0) return 1;
    return 0;
}

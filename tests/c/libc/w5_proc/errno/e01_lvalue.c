// FEATURES: libc.errno.errno libc.errno.EDOM libc.errno.ERANGE
// MODE: run
// EXIT: 0
#include <errno.h>

/* errno is a modifiable lvalue (C23 7.5p2-3). */
static int read_errno(void) { return errno; }

int main(void) {
    errno = EDOM;
    if (errno != EDOM) return 1;
    errno = errno + 1;
    if (errno != EDOM + 1) return 2;
    errno = ERANGE;
    if (read_errno() != ERANGE) return 3;
    errno *= 2;
    if (errno != ERANGE * 2) return 4;
    return 0;
}

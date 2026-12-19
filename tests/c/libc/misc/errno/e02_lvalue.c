// FEATURES: libc.errno.errno libc.errno.ERANGE libc.errno.EDOM
// EXIT: 0
// ORACLE: any
#include <errno.h>

int main(void) {
    errno = 0;
    if (errno != 0) return 1;
    errno = ERANGE;
    if (errno != ERANGE) return 2;
    errno = EDOM;
    if (errno != EDOM) return 3;
    if (errno == ERANGE) return 4;
    errno = errno + 1;                 /* arithmetic on the lvalue */
    if (errno != EDOM + 1) return 5;
    return 0;
}

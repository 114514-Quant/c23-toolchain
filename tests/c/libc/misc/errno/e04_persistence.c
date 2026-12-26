// FEATURES: libc.errno.errno libc.errno.ERANGE
// EXIT: 0
// ORACLE: any
#include <errno.h>

static void set_it(void) { errno = 42; }
static int read_it(void) { return errno; }

int main(void) {
    errno = 0;
    set_it();
    if (errno != 42) return 1;        /* visible across functions */
    errno = ERANGE;
    if (read_it() != ERANGE) return 2;
    return 0;
}

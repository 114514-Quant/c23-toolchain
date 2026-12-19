#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
// FEATURES: libc.unistd.sysconf
// MODE: run
// EXIT: 0
// ORACLE: gcc
// PH2-FIX-LIBC-REV D7: sysconf(_SC_ARG_MAX) follows glibc (at least
// _POSIX_ARG_MAX = 131072, derived from RLIMIT_STACK/4 on Linux) and
// _SC_CHILD_MAX is positive (glibc: RLIMIT_NPROC).
#include <unistd.h>
#include <limits.h>

int main(void) {
    long argmax = sysconf(_SC_ARG_MAX);
    if (argmax < 131072)
        return 1;

    long childmax = sysconf(_SC_CHILD_MAX);
    if (childmax <= 0)
        return 2;

    /* the other basic queries keep working */
    if (sysconf(_SC_PAGESIZE) <= 0)
        return 3;
    if (sysconf(_SC_OPEN_MAX) <= 0)
        return 4;
    if (sysconf(_SC_NPROCESSORS_ONLN) <= 0)
        return 5;
    return 0;
}

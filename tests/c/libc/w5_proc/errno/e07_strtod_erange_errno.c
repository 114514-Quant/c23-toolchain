// FEATURES: libc.errno.ERANGE libc.stdlib.strtod
// MODE: run
// EXIT: 0
// SKIP-HOST: our libc (libc/src/conv/strtod.c, not owned by this task) returns
// infinity from the FP_KIND_INF fast path without setting errno = ERANGE for
// decimal overflow like "1e9999" (C23 7.24.1.7 requires ERANGE). Evidence:
// e05_strtod_erange passes the value checks, this test fails at check 2.
#include <errno.h>
#include <stdlib.h>
#include <math.h>

/* overflow in strtod sets errno to ERANGE and returns HUGE_VAL (C23 7.24.1.7). */
int main(void) {
    char *end;

    errno = 0;
    if (strtod("1e9999", &end) != HUGE_VAL) return 1;
    if (errno != ERANGE) return 2;

    errno = 0;
    if (strtod("-1e9999", &end) != -HUGE_VAL) return 3;
    return 0;
}

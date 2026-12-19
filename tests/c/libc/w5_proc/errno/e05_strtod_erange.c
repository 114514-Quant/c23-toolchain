// FEATURES: libc.stdlib.strtod
// MODE: run
// EXIT: 0
#include <errno.h>
#include <stdlib.h>
#include <math.h>

/* overflow in strtod returns HUGE_VAL (C23 7.24.1.7); the errno side of the
   contract is covered by e07_strtod_erange_errno. */
int main(void) {
    char *end;

    if (strtod("1e9999", &end) != HUGE_VAL) return 1;
    if (strtod("-1e9999", &end) != -HUGE_VAL) return 2;
    if (end != (char *)0) {
        if (*end != '\0') return 3;
    }
    return 0;
}

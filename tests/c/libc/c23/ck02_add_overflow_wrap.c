// FEATURES: libc.stdckdint.ckd_add
// MODE: run
// EXIT: 0
// On overflow ckd_add returns true and stores the mathematical result
// wrapped around to the width of *result.
#include <stdckdint.h>

int main(void) {
    int r;
    if (!ckd_add(&r, 2147483647, 1)) return 1;
    if (r != -2147483648) return 2;
    short s;
    if (!ckd_add(&s, 32767, 1)) return 3;
    if (s != -32768) return 4;
    signed char c;
    if (!ckd_add(&c, 127, 1)) return 5;
    if (c != -128) return 6;
    long long ll;
    if (!ckd_add(&ll, 9223372036854775807LL, 1)) return 7;
    if (ll != -9223372036854775807LL - 1) return 8;
    return 0;
}

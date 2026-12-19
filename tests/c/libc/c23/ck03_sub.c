// FEATURES: libc.stdckdint.ckd_sub
// MODE: run
// EXIT: 0
#include <stdckdint.h>

int main(void) {
    int r;
    if (ckd_sub(&r, 10, 3)) return 1;
    if (r != 7) return 2;
    if (ckd_sub(&r, -2147483648, -1)) return 3;
    if (r != -2147483647) return 4;
    if (!ckd_sub(&r, -2147483648, 1)) return 5;
    if (r != 2147483647) return 6;
    long long rl;
    if (ckd_sub(&rl, 0, -2147483648)) return 7;
    if (rl != 2147483648LL) return 8;
    if (!ckd_sub(&rl, -9223372036854775807LL - 1, 1)) return 9;
    if (rl != 9223372036854775807LL) return 10;
    return 0;
}

// FEATURES: libc.stdckdint.ckd_add
// MODE: run
// EXIT: 0
// ckd_add returns false when the sum fits and stores it exactly.
#include <stdckdint.h>

int main(void) {
    int r;
    if (ckd_add(&r, 1, 2)) return 1;
    if (r != 3) return 2;
    if (ckd_add(&r, 2147483647, 0)) return 3;
    if (r != 2147483647) return 4;
    if (ckd_add(&r, -2147483647, -1)) return 5;
    if (r != -2147483648) return 6;
    long long rl;
    if (ckd_add(&rl, 2147483647, 2147483647)) return 7;
    if (rl != 4294967294LL) return 8;
    if (ckd_add(&rl, -9223372036854775807LL - 1, 0)) return 9;
    if (rl != -9223372036854775807LL - 1) return 10;
    return 0;
}

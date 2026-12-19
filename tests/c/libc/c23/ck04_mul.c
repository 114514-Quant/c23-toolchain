// FEATURES: libc.stdckdint.ckd_mul
// MODE: run
// EXIT: 0
#include <stdckdint.h>

int main(void) {
    int r;
    if (ckd_mul(&r, 100, 100)) return 1;
    if (r != 10000) return 2;
    if (!ckd_mul(&r, 100000, 100000)) return 3;
    if (r != 1410065408) return 4; /* 10^10 wrapped to 32 bits */
    long long rl;
    if (ckd_mul(&rl, 100000, 100000)) return 5;
    if (rl != 10000000000LL) return 6;
    if (!ckd_mul(&rl, 3037000500LL, 3037000500LL)) return 7;
    if (rl != -9223372036709301616LL) return 8; /* wrapped to 64 bits */
    short s;
    if (!ckd_mul(&s, 300, 300)) return 9;
    if (s != 24464) return 10; /* 90000 wrapped to 16 bits */
    return 0;
}

// FEATURES: libc.stdckdint.ckd_add libc.stdckdint.ckd_mul
// MODE: run
// EXIT: 0
// type2, type3 and the type of *result may differ; the operation is performed
// as if in infinite precision and converted to the type of *result.
#include <stdckdint.h>

int main(void) {
    long long rr;
    int a = 2147483647;
    int b = 1;
    if (ckd_add(&rr, a, b)) return 1;
    if (rr != 2147483648LL) return 2;

    unsigned char uc;
    if (ckd_add(&uc, 200, 55)) return 3;
    if (uc != 255) return 4;
    if (!ckd_add(&uc, 200, 56)) return 5;
    if (uc != 0) return 6; /* 256 wraps to 0 in 8 bits */

    long l;
    short x = -3;
    short y = -4;
    if (ckd_mul(&l, x, y)) return 7;
    if (l != 12) return 8;

    long long wide;
    if (ckd_mul(&wide, 100000, 100000)) return 9;
    if (wide != 10000000000LL) return 10;
    return 0;
}

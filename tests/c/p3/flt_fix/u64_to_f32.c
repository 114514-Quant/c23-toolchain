/* u64 -> f32 conversion of values >= 2^63 (F-AUDIT: came out 0 / garbage).
   All conversions run at run time through volatile operands. */
// FEATURES: lang.type.float-conv lang.type.int-conv
volatile unsigned long long v63m1 = 9223372036854775807ULL;  /* 2^63-1 */
volatile unsigned long long v63   = 9223372036854775808ULL;  /* 2^63   */
volatile unsigned long long v63p1 = 9223372036854775809ULL;  /* 2^63+1 */
volatile unsigned long long v15   = 13835058055282163712ULL; /* 1.5*2^63 */
volatile unsigned long long v64m1 = 18446744073709551615ULL; /* 2^64-1 */
volatile unsigned int vu32 = 4294967295U;                    /* 2^32-1 */
int main(void) {
    float f;
    f = v63m1; if (f != 0x1p63f) return 1;       /* nearest -> 2^63 */
    f = v63;   if (f != 0x1p63f) return 2;
    f = v63p1; if (f != 0x1p63f) return 3;       /* nearest -> 2^63 */
    f = v15;   if (f != 0x1.8p63f) return 4;     /* 1.5*2^63, exact */
    f = v64m1; if (f != 0x1p64f) return 5;       /* nearest -> 2^64 */
    f = vu32;  if (f != 0x1p32f) return 6;       /* u32 sanity */
    return 0;
}

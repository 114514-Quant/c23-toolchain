/* u64 -> double conversion of values >= 2^63 (F-AUDIT: came out 0 / garbage),
   plus the exact u64 -> long double path (x87 fild, 64-bit mantissa). */
// FEATURES: lang.type.float-conv lang.type.int-conv lang.type.long-double
volatile unsigned long long u63m1 = 9223372036854775807ULL;   /* 2^63-1 */
volatile unsigned long long u63   = 9223372036854775808ULL;   /* 2^63   */
volatile unsigned long long u63p1 = 9223372036854775809ULL;   /* 2^63+1 */
volatile unsigned long long u15   = 13835058055282163712ULL;  /* 1.5*2^63 */
volatile unsigned long long u64m1 = 18446744073709551615ULL;  /* 2^64-1 */
volatile unsigned long long u64m2048 = 18446744073709549568ULL; /* 2^64-2048 */
volatile unsigned long long u63p2048 = 9223372036854777856ULL;  /* 2^63+2048 */
int main(void) {
    volatile double d;
    d = u63m1; if (d != 0x1p63) return 1;
    d = u63;   if (d != 0x1p63) return 2;
    d = u63p1; if (d != 0x1p63) return 3;      /* nearest -> 2^63 */
    d = u15;   if (d != 0x1.8p63) return 4;    /* exact */
    d = u63p2048;if (d != 0x1.0000000000001p63) return 5;  /* exact */
    d = u64m2048; if (d != 0x1.fffffffffffffp63) return 6;   /* exact */
    d = u64m1; if (d != 0x1p64) return 7;      /* nearest -> 2^64 */
    volatile long double l;
    l = u64m1; if (l != 18446744073709551615.0L) return 9;  /* exact in f80 */
    l = u63m1; if (l != 9223372036854775807.0L) return 10;
    return 0;
}

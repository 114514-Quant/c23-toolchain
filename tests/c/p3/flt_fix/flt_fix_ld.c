/* long double -> unsigned conversions per C23 F.4 (x87 fisttp paths):
   out-of-range (x <= -1, x >= 2^N, NaN, +-Inf) raises FE_INVALID and keeps
   the gcc-compatible wrap value; -1 < x <= -0 is in range; in-range values
   with a fraction must NOT raise FE_INEXACT. */
// FEATURES: lang.type.float-conv lang.type.unsigned-wrap lang.type.nan-inf libc.fenv.FE_INVALID libc.fenv.FE_INEXACT libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <fenv.h>
volatile long double m3 = -3.0L;
volatile long double m1 = -1.0L;
volatile long double mh = -0.5L;
volatile long double mz = -0.0L;
volatile long double p25 = 2.5L;
volatile long double t31 = 2147483648.0L;           /* 2^31 */
volatile long double t32m1 = 4294967295.0L;         /* 2^32-1 */
volatile long double t32 = 4294967296.0L;           /* 2^32 */
volatile long double t63 = 9223372036854775808.0L;  /* 2^63 */
volatile long double t64m2048 = 18446744073709549568.0L; /* 2^64-2048 */
volatile long double t64 = 18446744073709551616.0L; /* 2^64 */
volatile long double nq, pinf, minf;
static void clr(void) { feclearexcept(FE_ALL_EXCEPT); }
static int inv(void) { return fetestexcept(FE_INVALID) != 0; }
static int inx(void) { return fetestexcept(FE_INEXACT) != 0; }
int main(void) {
    volatile long double z = 0.0L;
    nq = z / z; pinf = 1.0L / z; minf = -1.0L / z;
    /* unsigned long */
    clr(); volatile unsigned long b1 = m3;
    if (b1 != 18446744073709551613UL) return 1;   /* gcc wrap value */
    if (!inv()) return 2;                 /* out of range: FE_INVALID */
    clr(); volatile unsigned long b2 = m1;
    if (b2 != 18446744073709551615UL) return 3;
    if (!inv()) return 4;
    clr(); volatile unsigned long b3 = mh;
    if (b3 != 0UL) return 5;                      /* -0.5 is in range -> 0 */
    if (inv()) return 6;
    clr(); volatile unsigned long b4 = mz;
    if (b4 != 0UL) return 7;
    if (inv() || inx()) return 8;
    clr(); volatile unsigned long b5 = p25;
    if (b5 != 2UL) return 9;
    if (inv()) return 10;
    clr(); volatile unsigned long b6 = t63;
    if (b6 != 9223372036854775808UL) return 11;   /* exactly representable */
    if (inv() || inx()) return 12;                /* no flags at all */
    clr(); volatile unsigned long b7 = t64m2048;
    if (b7 != 18446744073709549568UL) return 13;
    if (inv() || inx()) return 14;
    clr(); volatile unsigned long b8 = t64;
    if (b8 != 0UL) return 15;
    if (!inv()) return 16;
    clr(); volatile unsigned long b9 = nq;
    if (b9 != 9223372036854775808UL) return 17;
    if (!inv()) return 18;
    clr(); volatile unsigned long b10 = pinf;
    if (b10 != 0UL) return 19;
    if (!inv()) return 20;
    clr(); volatile unsigned long b11 = minf;
    if (b11 != 9223372036854775808UL) return 21;
    if (!inv()) return 22;
    /* unsigned int */
    clr(); volatile unsigned a1 = t32m1;
    if (a1 != 4294967295u) return 23;
    if (inv() || inx()) return 24;
    clr(); volatile unsigned a2 = t32;
    if (a2 != 0u) return 25;
    if (!inv()) return 26;
    clr(); volatile unsigned a3 = m1;
    if (a3 != 4294967295u) return 27;
    if (!inv()) return 28;
    /* narrower unsigned targets */
    clr(); volatile unsigned char c1 = 300.5L;
    if (c1 != 44) return 29;
    if (!inv()) return 30;
    clr(); volatile unsigned char c2 = m1;
    if (c2 != 255) return 31;
    if (!inv()) return 32;
    clr(); volatile unsigned char c3 = 256.0L;
    if (c3 != 0) return 33;
    if (!inv()) return 34;
    clr(); volatile unsigned short s1 = 65536.0L;
    if (s1 != 0) return 35;
    if (!inv()) return 36;
    clr(); volatile unsigned short s2 = m1;
    if (s2 != 65535) return 37;
    if (!inv()) return 38;
    return 0;
}

/* float -> unsigned conversions per C23 F.4 (cvttss2si paths): out-of-range
   (x <= -1, x >= 2^N, NaN, +-Inf) raises FE_INVALID and keeps the
   gcc-compatible wrap value; -1 < x <= -0 is in range; in-range values with
   a fraction must NOT raise FE_INEXACT. */
// FEATURES: lang.type.float-conv lang.type.unsigned-wrap lang.type.nan-inf libc.fenv.FE_INVALID libc.fenv.FE_INEXACT libc.fenv.FE_ALL_EXCEPT libc.fenv.feclearexcept libc.fenv.fetestexcept
#include <fenv.h>
volatile float m3 = -3.0f;
volatile float m1 = -1.0f;
volatile float mh = -0.5f;
volatile float mz = -0.0f;
volatile float p25 = 2.5f;
volatile float t31 = 2147483648.0f;           /* 2^31 */
volatile float t24m1 = 16777215.0f;           /* 2^24-1, exact in f32 */
volatile float t32 = 4294967296.0f;           /* 2^32 */
volatile float t63 = 9223372036854775808.0f;  /* 2^63 */
volatile float t64 = 18446744073709551616.0f; /* 2^64 */
volatile float nq, pinf, minf;
static void clr(void) { feclearexcept(FE_ALL_EXCEPT); }
static int inv(void) { return fetestexcept(FE_INVALID) != 0; }
static int inx(void) { return fetestexcept(FE_INEXACT) != 0; }
int main(void) {
    nq = 0.0f / 0.0f; pinf = 1.0f / 0.0f; minf = -1.0f / 0.0f;
    /* unsigned int */
    clr(); volatile unsigned a1 = m3;
    if (a1 != 4294967293u) return 1;   /* gcc wrap value */
    if (!inv()) return 2;              /* out of range: FE_INVALID */
    clr(); volatile unsigned a2 = m1;
    if (a2 != 4294967295u) return 3;
    if (!inv()) return 4;
    clr(); volatile unsigned a3 = mh;
    if (a3 != 0u) return 5;
    if (inv()) return 6;
    clr(); volatile unsigned a4 = mz;
    if (a4 != 0u) return 7;
    if (inv() || inx()) return 8;
    clr(); volatile unsigned a5 = p25;
    if (a5 != 2u) return 9;
    if (inv()) return 10;
    clr(); volatile unsigned a6 = t31;
    if (a6 != 2147483648u) return 11;
    if (inv() || inx()) return 12;
    clr(); volatile unsigned a7 = t24m1;
    if (a7 != 16777215u) return 13;
    if (inv() || inx()) return 14;
    clr(); volatile unsigned a8 = t32;
    if (a8 != 0u) return 15;
    if (!inv()) return 16;
    clr(); volatile unsigned a9 = nq;
    if (a9 != 0u) return 17;
    if (!inv()) return 18;
    clr(); volatile unsigned a10 = pinf;
    if (a10 != 0u) return 19;
    if (!inv()) return 20;
    clr(); volatile unsigned a11 = minf;
    if (a11 != 0u) return 21;
    if (!inv()) return 22;
    /* unsigned long */
    clr(); volatile unsigned long b1 = m3;
    if (b1 != 18446744073709551613UL) return 23;
    if (!inv()) return 24;
    clr(); volatile unsigned long b2 = t63;
    if (b2 != 9223372036854775808UL) return 25;
    if (inv() || inx()) return 26;
    clr(); volatile unsigned long b3 = t64;
    if (b3 != 0UL) return 27;
    if (!inv()) return 28;
    clr(); volatile unsigned long b4 = nq;
    if (b4 != 9223372036854775808UL) return 29;
    if (!inv()) return 30;
    /* narrower unsigned targets */
    clr(); volatile unsigned char c1 = 300.5f;
    if (c1 != 44) return 31;
    if (!inv()) return 32;
    clr(); volatile unsigned char c2 = m1;
    if (c2 != 255) return 33;
    if (!inv()) return 34;
    clr(); volatile unsigned short s1 = 65536.0f;
    if (s1 != 0) return 35;
    if (!inv()) return 36;
    return 0;
}

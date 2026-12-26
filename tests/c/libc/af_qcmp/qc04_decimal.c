/* FIX-P2-MAN115: the 7.12.17 comparison macros on _Decimal32/64/128 operands are
   quiet too (decimal helpers in libc/src/dfp/math/dfm_qcmp.c): a NaN operand
   gives 0 (islessgreater 0, isunordered 1) without FE_INVALID; +-0 compare
   equal; +-inf and ordered pairs give the relational result.  Expected values are
   the 7.12.17 definitions (glibc has no decimal <math.h>, so no oracle). */
#include <fenv.h>
#include <math.h>
#include <stdio.h>
// FEATURES: libc.math.isgreater libc.math.isgreaterequal libc.math.isless libc.math.islessequal libc.math.islessgreater libc.math.isunordered libc.fenv.fetestexcept
// ORACLE: none
#define T(e) do { feclearexcept(FE_ALL_EXCEPT); int r_ = (e); \
                  printf(" %d%c", r_, fetestexcept(FE_INVALID) ? 'I' : '-'); } while (0)
#define ALL(a, b) do { T(isgreater(a, b)); T(isgreaterequal(a, b)); T(isless(a, b)); \
                       T(islessequal(a, b)); T(islessgreater(a, b)); T(isunordered(a, b)); \
                       printf("\n"); } while (0)
static void row32(const char *n, _Decimal32 a, _Decimal32 b) { printf("%s:", n); ALL(a, b); }
static void row64(const char *n, _Decimal64 a, _Decimal64 b) { printf("%s:", n); ALL(a, b); }
static void row128(const char *n, _Decimal128 a, _Decimal128 b) { printf("%s:", n); ALL(a, b); }
int main(void)
{
    volatile _Decimal32 a32 = 1.0DF, b32 = 2.0DF, n32 = __builtin_nand32("");
    volatile _Decimal64 a64 = 1.0DD, z64 = 0.0DD, mz64 = -0.0DD, n64 = __builtin_nand64(""),
                        i64 = __builtin_infd64();
    volatile _Decimal128 a128 = 1.0DL, b128 = 2.0DL, n128 = __builtin_nand128("");
    row32("d32 nan,1  ", n32, a32);
    row32("d32 1,nan  ", a32, n32);
    row32("d32 1,2    ", a32, b32);
    row64("d64 nan,nan", n64, n64);
    row64("d64 0,-0   ", z64, mz64);
    row64("d64 inf,1  ", i64, a64);
    row64("d64 -inf,1 ", -i64, a64);
    row128("d128 2,1   ", b128, a128);
    row128("d128 1,nan ", a128, n128);
    return 0;
}

/* FIX-P2-MAN115 (RO-AF finding 4): the 7.12.17 comparison macros are quiet —
   a quiet-NaN operand gives 0 (islessgreater 0, isunordered 1) and does NOT
   raise FE_INVALID, unlike the relational operators (F.9.3).  float, double and
   long double; NaN in either position; +-0, +-inf, ordered pairs; under all four
   rounding directions (comparisons do not depend on the rounding mode). */
#include <fenv.h>
#include <math.h>
#include <stdio.h>
// FEATURES: libc.math.isgreater libc.math.isgreaterequal libc.math.isless libc.math.islessequal libc.math.islessgreater libc.math.isunordered libc.fenv.fetestexcept
#define T(e) do { feclearexcept(FE_ALL_EXCEPT); int r_ = (e); \
                  printf(" %d%c", r_, fetestexcept(FE_INVALID) ? 'I' : '-'); } while (0)
#define ALL(a, b) do { T(isgreater(a, b)); T(isgreaterequal(a, b)); T(isless(a, b)); \
                       T(islessequal(a, b)); T(islessgreater(a, b)); T(isunordered(a, b)); \
                       printf("\n"); } while (0)
/* one row per call keeps every function small (the operands stay in their type) */
static void rowf(const char *n, float a, float b) { printf("%s:", n); ALL(a, b); }
static void rowd(const char *n, double a, double b) { printf("%s:", n); ALL(a, b); }
static void rowl(const char *n, long double a, long double b) { printf("%s:", n); ALL(a, b); }
static void rowfd(const char *n, float a, double b) { printf("%s:", n); ALL(a, b); }
int main(void)
{
    static const int modes[4] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    volatile float fn = NAN, f1 = 1.0f, fi = INFINITY;
    volatile double dn = NAN, d1 = 1.0, d2 = 2.0, dz = 0.0, dmz = -0.0, di = INFINITY;
    volatile long double ln = NAN, l1 = 1.0L, li = INFINITY;
    for (int m = 0; m < 4; m++) {
        fesetround(modes[m]);
        printf("mode%d\n", m);
        rowf("f nan,1   ", fn, f1);
        rowf("f 1,nan   ", f1, fn);
        rowf("f inf,1   ", fi, f1);
        rowd("d nan,nan ", dn, dn);
        rowd("d nan,inf ", dn, di);
        rowd("d 1,2     ", d1, d2);
        rowd("d 2,1     ", d2, d1);
        rowd("d 0,-0    ", dz, dmz);
        rowd("d -inf,1  ", -di, d1);
        rowl("l nan,1   ", ln, l1);
        rowl("l 1,nan   ", l1, ln);
        rowl("l inf,inf ", li, li);
        rowfd("mixed f,d ", fn, d1);
    }
    fesetround(FE_TONEAREST);
    /* negative control: the relational operator on a quiet NaN raises FE_INVALID */
    feclearexcept(FE_ALL_EXCEPT);
    volatile int r = dn < d1;
    printf("rel nan<1 : %d%c\n", r, fetestexcept(FE_INVALID) ? 'I' : '-');
    return 0;
}

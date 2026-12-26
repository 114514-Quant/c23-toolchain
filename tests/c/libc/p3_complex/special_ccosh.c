// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
// Annex G special values, normalized via signbit/isinf/isnan (zero signs and
// inf/nan classification exact; finite parts in fixed 4-decimal format).

#include <stdio.h>
#include <math.h>
#include <complex.h>

static void pr(long double re, long double im) {
  /* NaN sign is unspecified (C23 7.12/Annex G); mask it with a fixed 0. */
  int nr = isnan(re) != 0, ni = isnan(im) != 0;
  printf("sgn=%d%d inf=%d%d nan=%d%d",
         nr ? 0 : signbit(re) != 0, ni ? 0 : signbit(im) != 0,
         isinf(re) != 0, isinf(im) != 0, nr, ni);
  if (isinf(re) || isnan(re)) printf(" .");
  else if (re == 0) printf(" 0");
  else printf(" %.4f", (double)re);
  if (isinf(im) || isnan(im)) printf(" .\n");
  else if (im == 0) printf(" 0\n");
  else printf(" %.4f\n", (double)im);
}

static long double V(int i) {
  switch (i) {
  case 0: return 0.0L;
  case 1: return -0.0L;
  case 2: return 0.5L;
  case 3: return -0.5L;
  case 4: return 1.0L;
  case 5: return -1.0L;
  case 6: return 2.0L;
  case 7: return -2.0L;
  case 8: return INFINITY;
  case 9: return -INFINITY;
  default: return NAN;
  }
}
int main(void) {
  for (int i = 0; i < 11; i++)
    for (int j = 0; j < 11; j++) {
    printf("ccosh d %d %d ", i, j);
    pr(creal(ccosh(CMPLX((double)V(i), (double)V(j)))), cimag(ccosh(CMPLX((double)V(i), (double)V(j)))));
    printf("ccosh f %d %d ", i, j);
    pr(crealf(ccoshf(CMPLXF((float)V(i), (float)V(j)))), cimagf(ccoshf(CMPLXF((float)V(i), (float)V(j)))));
    printf("ccosh l %d %d ", i, j);
    pr(creal(ccoshl(CMPLXL(V(i), V(j)))), cimag(ccoshl(CMPLXL(V(i), V(j)))));
    }
  return 0;
}

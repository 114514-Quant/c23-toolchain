// FEATURES: lang.type.float-conv libc.fenv.feclearexcept libc.fenv.fetestexcept lang.opt.o2
// Integer-boundary conversions: out-of-range and NaN float->int raise
// FE_INVALID and return the impl-defined value; inexact conversions raise
// FE_INEXACT; exact ones raise nothing. Values printed as bits/ints.
#include <stdio.h>
extern int feclearexcept(int);
extern int fetestexcept(int);
#define FE_INVALID 0x01
#define FE_INEXACT 0x20
#define FE_ALL 0x3d
static volatile double dnan, d2p31, dm2p31, d1p5, d3, d2p24p1, dm2p24p3;
int main(void) {
  unsigned long long b;
  b = 0x7ff8000000000000ULL; dnan = *(double *)&b;
  d2p31 = 2147483648.0; dm2p31 = -2147483649.0;
  d1p5 = 1.5; d3 = 3.0; d2p24p1 = 16777217.0; dm2p24p3 = -16777219.0;
  int r = 0;
  feclearexcept(FE_ALL);
  int i1 = (int)dnan;
  printf("i1 %d %d\n", i1, (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  int i2 = (int)d2p31;
  printf("i2 %d %d\n", i2, (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  int i3 = (int)dm2p31;
  printf("i3 %d %d\n", i3, (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  int i4 = (int)d1p5;
  printf("i4 %d %d\n", i4, (fetestexcept(FE_ALL) & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  int i5 = (int)d3;
  printf("i5 %d %d\n", i5, fetestexcept(FE_ALL) == 0);
  feclearexcept(FE_ALL);
  float f1 = (float)d2p24p1;       /* 2^24+1 -> ties-to-even 2^24 */
  printf("f1 %08x %d\n", *(unsigned int *)&f1,
         (fetestexcept(FE_ALL) & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  float f2 = (float)dm2p24p3;      /* -(2^24+3) -> -16777220 */
  printf("f2 %08x %d\n", *(unsigned int *)&f2,
         (fetestexcept(FE_ALL) & FE_INEXACT) != 0);
  return r;
}

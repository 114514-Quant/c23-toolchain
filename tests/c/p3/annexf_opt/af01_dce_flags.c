// FEATURES: lang.type.float-arith libc.fenv.feclearexcept libc.fenv.fetestexcept lang.opt.o2
// Discarded (result-unused) FP operations that raise exception flags must NOT
// be deleted by DCE: with FENV_ACCESS ON the flags are observable state.
#include <stdio.h>
extern int feclearexcept(int);
extern int fetestexcept(int);
#define FE_INVALID 0x01
#define FE_DIVBYZERO 0x04
#define FE_OVERFLOW 0x08
#define FE_UNDERFLOW 0x10
#define FE_INEXACT 0x20
#define FE_ALL 0x3d
static volatile double one = 1.0, zero = 0.0, three = 3.0;
static double infv, qnan, big, tiny;
static void setbits(double *p, unsigned long long b) {
  unsigned long long *q = (unsigned long long *)p; *q = b;
}
static int fl(void) { return fetestexcept(FE_ALL); }
int main(void) {
  setbits(&infv, 0x7ff0000000000000ULL);
  setbits(&qnan, 0x7ff8000000000000ULL);
  big = 0x1p1023; tiny = 0x1p-1074;
  int r = 0;
  feclearexcept(FE_ALL);
  infv * zero;                       /* FE_INVALID, result discarded */
  printf("inf*0 %d\n", (fl() & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  one / zero;                        /* FE_DIVBYZERO, result discarded */
  printf("1/0 %d\n", (fl() & FE_DIVBYZERO) != 0);
  feclearexcept(FE_ALL);
  big * big;                         /* FE_OVERFLOW|FE_INEXACT, discarded */
  printf("ovf %d\n", (fl() & FE_OVERFLOW) != 0 && (fl() & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  tiny * tiny;                       /* FE_UNDERFLOW|FE_INEXACT, discarded */
  printf("und %d\n", (fl() & FE_UNDERFLOW) != 0 && (fl() & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  one / three;                       /* FE_INEXACT only, discarded */
  printf("inx %d\n", fl() == FE_INEXACT);
  feclearexcept(FE_ALL);
  for (int i = 0; i < 3; i++) {
    volatile double d1 = 1.0;
    d1 / zero;                       /* discarded inside loop */
  }
  printf("loop %d\n", (fl() & FE_DIVBYZERO) != 0);
  return r;
}

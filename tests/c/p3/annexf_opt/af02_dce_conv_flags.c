// FEATURES: lang.type.float-conv libc.fenv.feclearexcept libc.fenv.fetestexcept lang.opt.o2
// Discarded float<->int conversions that raise flags must NOT be deleted.
#include <stdio.h>
extern int feclearexcept(int);
extern int fetestexcept(int);
#define FE_INVALID 0x01
#define FE_OVERFLOW 0x08
#define FE_UNDERFLOW 0x10
#define FE_INEXACT 0x20
#define FE_ALL 0x3d
static volatile double dnan, dinf, d2p31, d1p5, d3;
static volatile double d2p1023, d2p300, d2p24p1;
static void setbits(double *p, unsigned long long b) {
  unsigned long long *q = (unsigned long long *)p; *q = b;
}
static int fl(void) { return fetestexcept(FE_ALL); }
int main(void) {
  setbits(&dnan, 0x7ff8000000000000ULL);
  setbits(&dinf, 0x7ff0000000000000ULL);
  d2p31 = 2147483648.0; d1p5 = 1.5; d3 = 3.0;
  d2p1023 = 0x1p1023; d2p300 = 0x1p1023; d2p24p1 = 16777217.0;
  int r = 0;
  feclearexcept(FE_ALL);
  (void)(int)dnan;                   /* FE_INVALID, result discarded */
  printf("nan %d\n", (fl() & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  (void)(int)dinf;                   /* FE_INVALID, discarded */
  printf("inf %d\n", (fl() & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  (void)(int)d2p31;                  /* out of range: FE_INVALID */
  printf("2p31 %d\n", (fl() & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  (void)(int)d1p5;                   /* inexact: FE_INEXACT */
  printf("1p5 %d\n", (fl() & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  (void)(int)d3;                     /* exact: no flags */
  printf("3 %d\n", fl() == 0);
  feclearexcept(FE_ALL);
  (void)(float)d2p1023;              /* fptrunc overflow: OVERFLOW|INEXACT */
  printf("fov %d\n", (fl() & FE_OVERFLOW) != 0 && (fl() & FE_INEXACT) != 0);
  feclearexcept(FE_ALL);
  (void)(float)d2p24p1;              /* sitofp inexact: INEXACT */
  printf("finx %d\n", (fl() & FE_INEXACT) != 0);
  return r;
}

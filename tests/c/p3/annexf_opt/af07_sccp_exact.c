// FEATURES: lang.type.float-arith lang.type.float-conv libc.fenv.feclearexcept
//          libc.fenv.fetestexcept lang.opt.ssa lang.opt.o2
// Boundary cases the optimizer MAY keep folding: exact flag-free arithmetic
// on constants (2.0+3.0), and float<->int bit-pattern conversions of runtime
// values must produce identical bits at every optimization level.
#include <stdio.h>
#define FE_ALL 0x3d
extern int feclearexcept(int);
extern int fetestexcept(int);
static unsigned long long ubits(double d) { return *(unsigned long long *)&d; }
static double dbits(unsigned long long b) { return *(double *)&b; }
int main(void) {
  double e = 2.0 + 3.0;            /* exact, flag-free: foldable */
  printf("e %d\n", e == 5.0);
  double m = 4.0 * 2.0;
  printf("m %d\n", m == 8.0);
  feclearexcept(FE_ALL);
  double x = 2.0 + 3.0;
  printf("xflags %d\n", fetestexcept(FE_ALL) == 0);
  /* type-punning a runtime NaN through pointer casts: bits must match */
  double nanv = dbits(0x7ff8000000000001ULL);
  unsigned long long b1 = ubits(nanv);
  double back = dbits(b1);
  printf("pun %d\n", ubits(back) == 0x7ff8000000000001ULL);
  return 0;
}

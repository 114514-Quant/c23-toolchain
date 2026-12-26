// FEATURES: lang.type.float-arith libc.fenv.feclearexcept libc.fenv.fetestexcept lang.opt.o2
// Signed zero, quiet/signalling NaN, infinities: arithmetic results (as bit
// patterns) and the exception flags they raise must survive optimization.
#include <stdio.h>
extern int feclearexcept(int);
extern int fetestexcept(int);
#define FE_INVALID 0x01
#define FE_DIVBYZERO 0x04
#define FE_ALL 0x3d
static unsigned long long ubits(double d) { return *(unsigned long long *)&d; }
static double mk(unsigned long long b) { return *(double *)&b; }
static volatile double pinf, ninf, qnan, snan, pz, nz, one;
int main(void) {
  pinf = mk(0x7ff0000000000000ULL);
  ninf = mk(0xfff0000000000000ULL);
  qnan = mk(0x7ff8000000000000ULL);
  snan = mk(0x7ff0000000000001ULL);
  pz = mk(0x0000000000000000ULL);
  nz = mk(0x8000000000000000ULL);
  one = 1.0;
  feclearexcept(FE_ALL);
  double a = pinf - pinf;          /* qNaN, FE_INVALID */
  printf("a %016llx %d\n", ubits(a), (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  double b = pinf * pz;            /* qNaN, FE_INVALID */
  printf("b %016llx %d\n", ubits(b), (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  double c = one / pz;             /* +inf, FE_DIVBYZERO */
  printf("c %016llx %d\n", ubits(c), (fetestexcept(FE_ALL) & FE_DIVBYZERO) != 0);
  feclearexcept(FE_ALL);
  double d = ninf / one;           /* -inf, no flags */
  printf("d %d %d\n", ubits(d) == 0xfff0000000000000ULL, fetestexcept(FE_ALL) == 0);
  feclearexcept(FE_ALL);
  double e = snan + one;           /* quietened sNaN, FE_INVALID */
  printf("e %d %d\n", (ubits(e) >> 51) != 0, (fetestexcept(FE_ALL) & FE_INVALID) != 0);
  feclearexcept(FE_ALL);
  double f = qnan == qnan;         /* false, no flags */
  printf("f %d %d\n", f == 0.0, fetestexcept(FE_ALL) == 0);
  feclearexcept(FE_ALL);
  double g = nz + pz;              /* +0 */
  double h = nz + nz;              /* -0 */
  double i = nz * pz;              /* -0 */
  printf("g %d h %d i %d\n", ubits(g) == 0ULL, ubits(h) == 0x8000000000000000ULL,
         ubits(i) == 0x8000000000000000ULL);
  return 0;
}

// FEATURES: lang.type.float-arith libc.fenv.fesetround libc.fenv.feclearexcept
//          libc.fenv.fetestexcept lang.opt.loop lang.opt.ssa lang.opt.o2
// LICM must not hoist FP ops out of loops that may execute zero times or
// across fesetround; CSE must not merge identical FP ops evaluated under
// different rounding modes. Operands are plain parameters (vregs) so the
// pre-fix passes actually see them as invariant/duplicate.
#include <stdio.h>
extern int feclearexcept(int);
extern int fetestexcept(int);
extern int fesetround(int);
#define FE_DIVBYZERO 0x04
#define FE_INEXACT 0x20
#define FE_ALL 0x3d
#define FE_TONEAREST 0x0000
#define FE_UPWARD 0x0800
static unsigned long long ubits(double d) { return *(unsigned long long *)&d; }
static double loopdiv(int n, double one, double zero) {
  double t = 0.0;
  for (int i = 0; i < n; i++) t = one / zero;
  return t;
}
static double modediv(int n, double one, double three, int mode) {
  double t = 0.0;
  for (int i = 0; i < n; i++) { fesetround(mode); t = one / three; }
  return t;
}
static double twomodes(double one, double three) {
  fesetround(FE_TONEAREST);
  double a = one / three;
  fesetround(FE_UPWARD);
  double b = one / three;
  return a - b;
}
int main(void) {
  int r = 0;
  feclearexcept(FE_ALL);
  double t0 = loopdiv(0, 1.0, 2.0);   /* zero iterations: no flags at all */
  printf("zero %d %d\n", t0 == 0.0, fetestexcept(FE_ALL) == 0);
  feclearexcept(FE_ALL);
  double t1 = loopdiv(2, 1.0, 0.0);   /* executes: DIVBYZERO must appear */
  printf("divz %d %d\n", t1 > 0.0, (fetestexcept(FE_ALL) & FE_DIVBYZERO) != 0);
  feclearexcept(FE_ALL);
  double m = modediv(2, 1.0, 3.0, FE_UPWARD);
  printf("mode %016llx %d\n", ubits(m), (fetestexcept(FE_ALL) & FE_INEXACT) != 0);
  double d = twomodes(1.0, 3.0);
  printf("gvn %d\n", d != 0.0);
  return r;
}

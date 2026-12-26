// FEATURES: lang.opt.ssa lang.opt.o1 lang.type.float-arith lang.libc.fenv
// ORACLE: any
#include <fenv.h>
#include <stdio.h>
/* fenv exception flags feeding branches, repeated rows: the optimizer must
   keep the flag side effects while folding the value computations. */
#define T(e) do { feclearexcept(FE_ALL_EXCEPT); int r_ = (e); \
                  printf(" %d%c", r_, fetestexcept(FE_INVALID) ? 'I' : '-'); } while (0)
int main(void) {
  volatile double q = 0.0, d1 = 1.0, d2 = 2.0;
  double dn = q / q;             /* runtime NaN, flags must be raised */
  double dn2 = q / q;            /* second NaN: dn < dn2 must not fold */
  int s = 0;
  T(dn < d1); T(d1 < d2); T(d1 > d2); T(d2 < d1); T(dn < dn2);
  s += fetestexcept(FE_INVALID) ? 1 : 0;
  T(dn2 < d1); T(d2 < d1); T(dn2 < dn); T(d1 < d2); T(dn > d2);
  s += fetestexcept(FE_INVALID) ? 2 : 0;
  printf("s=%d\n", s);
  return 0;
}

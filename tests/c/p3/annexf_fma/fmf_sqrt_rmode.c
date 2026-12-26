/* fmf_sqrt_rmode
   Regression for the af_sqrt_rmode drift: the same sqrt argument is
   evaluated under all four rounding modes with no intervening
   feclearexcept, so every case must be computed under the mode that is
   current when the call happens — a stale round-to-nearest result (from
   a wrong expectation snapshot or an optimiser that treats the calls as
   invariant across fesetround) fails the non-default modes.
   Expected values verified by exact rational arithmetic:
     0x3ff6a09e667f3bcc^2 < 2 < 0x3ff6a09e667f3bcd^2
     0x3ffbb67ae8584caa^2 < 3 < 0x3ffbb67ae8584cab^2
     0x4001e3779b97f4a7^2 < 5 < 0x4001e3779b97f4a8^2 */
// FEATURES: libc.math.sqrt libc.fenv.fesetround
// ORACLE: none
#include "fmf_fenv.h"
int main(void) {
  volatile double v2 = 0x1.0000000000000p+1;   /* 2 */
  volatile double v3 = 0x1.8000000000000p+1;   /* 3 */
  volatile double v5 = 0x1.4000000000000p+2;   /* 5 */
  fesetround(FE_TONEAREST);
  af_d("c1", sqrt(v2));
  af_d("c2", sqrt(v3));
  af_d("c3", sqrt(v5));
  fesetround(FE_UPWARD);
  af_d("c4", sqrt(v2));
  af_d("c5", sqrt(v2));
  af_d("c6", sqrt(v3));
  af_d("c7", sqrt(v5));
  fesetround(FE_DOWNWARD);
  af_d("c8", sqrt(v2));
  af_d("c9", sqrt(v3));
  af_d("c10", sqrt(v5));
  fesetround(FE_TOWARDZERO);
  af_d("c11", sqrt(v2));
  af_d("c12", sqrt(v3));
  af_d("c13", sqrt(v5));
  return 0;
}

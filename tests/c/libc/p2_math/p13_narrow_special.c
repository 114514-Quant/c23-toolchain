/* Special values across the narrowing operations: infinities, NaN, zeros. */
#define __STDC_WANT_IEC_60559_EXT__ 1
#include <fenv.h>
#include <errno.h>
#include <math.h>
// FEATURES: libc.math.fadd libc.math.fmul libc.math.fdiv libc.math.ffma
// EXIT: 0
int main(void) {
  volatile double inf = INFINITY, nanv = NAN, one = 1.0, zero = 0.0;

  if (fadd(inf, one) != INFINITY) return 1;
  if (fadd(-inf, -inf) != -INFINITY) return 2;
  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  if (!isnan(fadd(inf, -inf))) return 3;           /* inf - inf */
  if (fetestexcept(FE_INVALID) != FE_INVALID) return 4;
  if (errno != EDOM) return 5;

  if (!isnan(fmul(inf, zero))) return 6;           /* inf * 0 */
  if (!fetestexcept(FE_INVALID)) return 7;

  feclearexcept(FE_ALL_EXCEPT);
  errno = 0;
  if (!isnan(fdiv(inf, inf))) return 8;            /* inf / inf */
  if (!fetestexcept(FE_INVALID)) return 9;
  if (errno != EDOM) return 10;

  if (!isnan(ffma(inf, zero, one))) return 11;     /* inf * 0 + 1 */
  if (!isnan(fadd(nanv, one))) return 12;
  if (!isnan(fsqrt(nanv))) return 13;
  return 0;
}

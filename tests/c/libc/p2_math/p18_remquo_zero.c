/* remquo with special arguments (NaN, inf, zero divisor): the return value
   is fully specified, but the value stored in *quo is unspecified
   (C23 7.12.10.3), so only the return value is checked. */
#include <math.h>
// FEATURES: libc.math.remquo libc.math.remquof libc.math.remquol
// EXIT: 0
int main(void) {
  int q;
  volatile double inf = INFINITY, nanv = NAN, zero = 0.0, one = 1.0;
  volatile float finf = INFINITY, fnan = NAN, fzero = 0.0f, fone = 1.0f;
  volatile long double linf = INFINITY, lnan = NAN, lzero = 0.0L, lone = 1.0L;

  q = 99; if (!isnan(remquo(one, zero, &q))) return 1;
  q = 99; if (!isnan(remquo(inf, one, &q))) return 2;
  q = 99; if (!isnan(remquo(nanv, one, &q))) return 3;
  q = 99; if (remquo(zero, one, &q) != 0.0 || q != 0) return 4;
  q = 99; if (!isnan(remquof(fone, fzero, &q))) return 5;
  q = 99; if (!isnan(remquol(linf, lone, &q))) return 6;
  q = 99; if (!isnan(remquol(lnan, lone, &q))) return 7;
  return 0;
}

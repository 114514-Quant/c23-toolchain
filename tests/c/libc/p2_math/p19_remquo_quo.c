/* remquo normal cases: remainder (round-to-nearest) and quotient low bits.
   C23 7.12.10.3 only guarantees that *quo has the sign of x/y and that its
   absolute value mod 8 matches the quotient, so quotients needing more than
   3 bits are compared mod 8. */
#include <stdlib.h>
#include <math.h>
// FEATURES: libc.math.remquo libc.math.remquof libc.math.remquol
// EXIT: 0
int main(void) {
  int q;
  volatile double x, y;
  volatile float xf, yf;
  volatile long double xl, yl;

  x = 9.5; y = 2.25;                       /* 9.5 = 4*2.25 + 0.5 */
  if (remquo(x, y, &q) != 0.5 || q != 4) return 1;
  x = -9.5; y = 2.25;
  if (remquo(x, y, &q) != -0.5 || q != -4) return 2;
  x = 100.0; y = 7.0;                      /* quotient 14, low 3 bits 110 */
  if (remquo(x, y, &q) != 2.0 || (q & 7) != (14 & 7) || q <= 0) return 3;
  x = -100.0; y = 7.0;                     /* quotient -14 */
  if (remquo(x, y, &q) != -2.0 || (abs(q) & 7) != (14 & 7) || q >= 0) return 4;
  x = 1.0; y = INFINITY;                   /* y = inf: remquo = x, *quo unspecified */
  if (remquo(x, y, &q) != 1.0) return 5;
  xf = 9.5f; yf = 2.25f;
  if (remquof(xf, yf, &q) != 0.5f || q != 4) return 6;
  xl = 9.5L; yl = 2.25L;
  if (remquol(xl, yl, &q) != 0.5L || q != 4) return 7;
  return 0;
}

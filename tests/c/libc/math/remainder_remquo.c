// EXIT: 0
// FEATURES: libc.math.remainder libc.math.remainderf libc.math.remainderl libc.math.remquo libc.math.remquof libc.math.remquol
#include <math.h>
int main(void) {
  /* remainder: x - n*y with n the nearest integer to x/y (ties to even) */
  if (remainder(5.0, 3.0) != -1.0) return 1;
  if (remainder(4.0, 3.0) != 1.0) return 2;
  if (remainder(6.0, 3.0) != 0.0) return 3;
  if (remainder(7.0, 3.0) != 1.0) return 4;
  if (remainder(-5.0, 3.0) != 1.0) return 5;
  if (remainderf(7.0, 2.0) != -1.0f) return 6;
  if (remainderl(5.0L, 3.0L) != -1.0L) return 7;
  int q;
  if (remquo(5.0, 3.0, &q) != -1.0) return 8;
  if (q != 2) return 9;
  if (remquo(21.0, 5.0, &q) != 1.0) return 10;
  if (q != 4) return 11;
  if (remquo(-7.0, 2.0, &q) != 1.0) return 12;
  if (q != -4) return 13;
  if (remquof(5.0f, 3.0f, &q) != -1.0f) return 14;
  if (q != 2) return 15;
  if (remquol(7.0L, 3.0L, &q) != 1.0L) return 16;
  if (q != 2) return 17;
  return 0;
}

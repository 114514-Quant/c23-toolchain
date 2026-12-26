// FEATURES: libc.math.nearbyint libc.math.nearbyintf libc.math.nearbyintl
#include <math.h>
// EXIT: 0
#include <fenv.h>
int main(void) {
  if (nearbyint(2.5) != 2.0) return 1;
  if (nearbyint(3.5) != 4.0) return 2;
  if (nearbyint(-2.5) != -2.0) return 3;
  if (nearbyint(2.7) != 3.0) return 4;
  if (nearbyintf(2.5f) != 2.0f) return 5;
  if (nearbyintl(3.5L) != 4.0L) return 6;
  /* nearbyint must not raise the inexact exception */
  feclearexcept(FE_ALL_EXCEPT);
  volatile double h = 2.5;
  volatile double r = nearbyint(h);
  if (fetestexcept(FE_INEXACT) != 0) return 7;
  if (r != 2.0) return 8;
  return 0;
}

// FEATURES: libc.math.fabs libc.math.fabsf libc.math.fabsl
#include <math.h>
// EXIT: 0
int main(void) {
  if (fabs(-3.5) != 3.5) return 1;
  if (fabs(3.5) != 3.5) return 2;
  if (fabs(-0.0) != 0.0) return 3;
  if (signbit(fabs(-0.0)) != 0) return 4;
  if (fabsf(-2.5f) != 2.5f) return 5;
  if (fabsf(2.5f) != 2.5f) return 6;
  if (fabsl(-2.5L) != 2.5L) return 7;
  if (!(fabs(-__builtin_huge_val()) > 0)) return 8;
  if (!(fabs(-1.0) * 0.0 == 0.0)) return 9;
  volatile double nanv = 0.0;
  nanv = 0.0 / 0.0;
  if (!(fabs(nanv) != fabs(nanv))) return 10;
  return 0;
}

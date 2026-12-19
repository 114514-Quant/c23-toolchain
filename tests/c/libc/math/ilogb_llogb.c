// EXIT: 0
// FEATURES: libc.math.ilogb libc.math.ilogbf libc.math.ilogbl libc.math.llogb libc.math.llogbf libc.math.llogbl
#include <math.h>
int main(void) {
  volatile double zero = 0.0;
  volatile double infv = 1.0 / zero;
  if (ilogb(12.0) != 3) return 1;
  if (ilogb(0.5) != -1) return 2;
  if (ilogb(1.0) != 0) return 3;
  if (ilogb(8.0) != 3) return 4;
  if (ilogb(0.0) != FP_ILOGB0) return 5;
  if (ilogb(infv) != 2147483647) return 6;
  if (ilogbf(8.0f) != 3) return 7;
  if (ilogbl(0.5L) != -1) return 8;
  if (llogb(12.0) != 3) return 9;
  if (llogbf(8.0f) != 3) return 10;
  if (llogbl(0.5L) != -1) return 11;
  return 0;
}

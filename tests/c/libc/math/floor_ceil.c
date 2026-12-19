// FEATURES: libc.math.floor libc.math.floorf libc.math.floorl libc.math.ceil libc.math.ceilf libc.math.ceill
#include <math.h>
// EXIT: 0
int main(void) {
  if (floor(2.5) != 2.0) return 1;
  if (floor(-2.5) != -3.0) return 2;
  if (floor(0.0) != 0.0) return 3;
  if (floor(3.0) != 3.0) return 4;
  if (floorf(2.5f) != 2.0f) return 5;
  if (floorf(-2.5f) != -3.0f) return 6;
  if (floorl(2.5L) != 2.0L) return 7;
  if (floorl(-2.5L) != -3.0L) return 8;
  if (ceil(2.5) != 3.0) return 9;
  if (ceil(-2.5) != -2.0) return 10;
  if (ceil(0.0) != 0.0) return 11;
  if (ceilf(2.5f) != 3.0f) return 12;
  if (ceilf(-2.5f) != -2.0f) return 13;
  if (ceill(2.5L) != 3.0L) return 14;
  if (ceill(-2.5L) != -2.0L) return 15;
  return 0;
}

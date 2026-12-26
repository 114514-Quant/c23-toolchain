// EXIT: 0
// FEATURES: libc.math.copysign libc.math.copysignf libc.math.copysignl
#include <math.h>
int main(void) {
  if (copysign(2.0, -3.0) != -2.0) return 1;
  if (copysign(-2.0, 3.0) != 2.0) return 2;
  if (copysign(2.0, 3.0) != 2.0) return 3;
  if (copysign(-2.0, -3.0) != -2.0) return 4;
  if (signbit(copysign(1.0, -1.0)) != 1) return 5;
  if (signbit(copysign(-1.0, 1.0)) != 0) return 6;
  if (signbit(copysign(0.0, -1.0)) != 1) return 7;
  if (signbit(copysign(-0.0, 1.0)) != 0) return 8;
  if (copysignf(1.0f, -1.0f) != -1.0f) return 9;
  if (copysignl(-1.0L, 1.0L) != 1.0L) return 10;
  return 0;
}

// FEATURES: libc.math.trunc libc.math.truncf libc.math.truncl
#include <math.h>
// EXIT: 0
int main(void) {
  if (trunc(2.7) != 2.0) return 1;
  if (trunc(-2.7) != -2.0) return 2;
  if (trunc(2.5) != 2.0) return 3;
  if (trunc(-2.5) != -2.0) return 4;
  if (trunc(0.0) != 0.0) return 5;
  if (truncf(2.9f) != 2.0f) return 6;
  if (truncf(-2.9f) != -2.0f) return 7;
  if (truncl(2.5L) != 2.0L) return 8;
  if (truncl(-2.5L) != -2.0L) return 9;
  return 0;
}

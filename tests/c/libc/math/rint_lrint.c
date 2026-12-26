// FEATURES: libc.math.rint libc.math.rintf libc.math.rintl libc.math.lrint libc.math.lrintf libc.math.lrintl libc.math.llrint libc.math.llrintf libc.math.llrintl
#include <math.h>
// EXIT: 0
int main(void) {
  /* default rounding mode is to-nearest-even */
  if (rint(2.5) != 2.0) return 1;
  if (rint(3.5) != 4.0) return 2;
  if (rint(-2.5) != -2.0) return 3;
  if (rint(2.7) != 3.0) return 4;
  if (rintf(2.5f) != 2.0f) return 5;
  if (rintl(3.5L) != 4.0L) return 6;
  if (lrint(2.5) != 2) return 7;
  if (lrint(3.5) != 4) return 8;
  if (lrint(-2.5) != -2) return 9;
  if (lrint(2.7) != 3) return 10;
  if (lrintf(2.5f) != 2) return 11;
  if (lrintl(3.5L) != 4) return 12;
  if (llrint(2.5) != 2) return 13;
  if (llrint(-3.5) != -4) return 14;
  if (llrintf(2.5f) != 2) return 15;
  if (llrintl(3.5L) != 4) return 16;
  return 0;
}

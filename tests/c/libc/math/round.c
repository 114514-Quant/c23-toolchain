// FEATURES: libc.math.round libc.math.roundf libc.math.roundl
#include <math.h>
// EXIT: 0
int main(void) {
  /* round: halfway cases round away from zero */
  if (round(2.5) != 3.0) return 1;
  if (round(-2.5) != -3.0) return 2;
  if (round(2.4) != 2.0) return 3;
  if (round(2.6) != 3.0) return 4;
  if (round(-2.4) != -2.0) return 5;
  if (round(0.0) != 0.0) return 6;
  if (roundf(3.5f) != 4.0f) return 7;
  if (roundf(-3.5f) != -4.0f) return 8;
  if (roundl(2.5L) != 3.0L) return 9;
  if (roundl(-2.5L) != -3.0L) return 10;
  return 0;
}

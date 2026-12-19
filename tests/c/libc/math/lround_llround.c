// FEATURES: libc.math.lround libc.math.lroundf libc.math.lroundl libc.math.llround libc.math.llroundf libc.math.llroundl
#include <math.h>
// EXIT: 0
int main(void) {
  /* lround/llround: halfway cases round away from zero */
  if (lround(2.5) != 3) return 1;
  if (lround(-2.5) != -3) return 2;
  if (lround(2.4) != 2) return 3;
  if (lroundf(2.5f) != 3) return 4;
  if (lroundf(-2.5f) != -3) return 5;
  if (lroundl(2.5L) != 3) return 6;
  if (llround(3.5) != 4) return 7;
  if (llround(-3.5) != -4) return 8;
  if (llroundf(2.5f) != 3) return 9;
  if (llroundl(-3.5L) != -4) return 10;
  return 0;
}

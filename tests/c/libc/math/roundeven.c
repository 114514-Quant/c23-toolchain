// FEATURES: libc.math.roundeven libc.math.roundevenf libc.math.roundevenl
#include <math.h>
// EXIT: 0
int main(void) {
  /* roundeven: halfway cases round to even */
  if (roundeven(2.5) != 2.0) return 1;
  if (roundeven(3.5) != 4.0) return 2;
  if (roundeven(-2.5) != -2.0) return 3;
  if (roundeven(-3.5) != -4.0) return 4;
  if (roundeven(2.7) != 3.0) return 5;
  if (roundeven(2.3) != 2.0) return 6;
  if (roundeven(0.0) != 0.0) return 7;
  if (roundevenf(2.5f) != 2.0f) return 8;
  if (roundevenf(3.5f) != 4.0f) return 9;
  if (roundevenl(2.5L) != 2.0L) return 10;
  if (roundevenl(3.5L) != 4.0L) return 11;
  return 0;
}

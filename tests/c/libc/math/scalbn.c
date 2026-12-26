// EXIT: 0
// FEATURES: libc.math.scalbn libc.math.scalbnf libc.math.scalbnl libc.math.scalbln libc.math.scalblnf libc.math.scalblnl
#include <math.h>
int main(void) {
  if (scalbn(1.5, 3) != 12.0) return 1;
  if (scalbn(1.0, 0) != 1.0) return 2;
  if (scalbn(1.0, -1) != 0.5) return 3;
  if (scalbnf(1.0, 3) != 8.0f) return 4;
  if (scalbnl(1.5L, 3) != 12.0L) return 5;
  if (scalbln(1.5, 3) != 12.0) return 6;
  if (scalbln(1.0, 0) != 1.0) return 7;
  if (scalblnf(1.0, 3) != 8.0f) return 8;
  if (scalblnl(1.5L, 3) != 12.0L) return 9;
  if (scalbn(0.0, 100) != 0.0) return 10;
  return 0;
}

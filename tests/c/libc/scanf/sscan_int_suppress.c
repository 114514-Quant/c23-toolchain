// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* suppressed conversions are performed but not counted */
  if (sscanf("1 2 3", "%*d %*d %d", &a) != 1 || a != 3) return 1;
  /* only suppressed conversions: return value is 0, not EOF */
  if (sscanf("1 2", "%*d %*d", &a) != 0) return 2;
  /* suppressed with width */
  if (sscanf("12345", "%*2d%d", &a) != 1 || a != 345) return 3;
  /* suppressed does not consume an argument */
  if (sscanf("7 8", "%*d%d", &b) != 1 || b != 8) return 4;
  return 0;
}

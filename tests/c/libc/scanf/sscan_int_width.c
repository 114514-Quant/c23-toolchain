// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* width limits the number of characters consumed */
  if (sscanf("1234", "%2d", &a) != 1 || a != 12) return 1;
  if (sscanf("1234", "%2d%d", &a, &b) != 2 || a != 12 || b != 34) return 2;
  /* width includes the sign */
  if (sscanf("-1234", "%3d", &a) != 1 || a != -12) return 3;
  /* width larger than needed is fine */
  if (sscanf("42", "%10d", &a) != 1 || a != 42) return 4;
  /* width 1 reads a single digit */
  if (sscanf("987", "%1d%d", &a, &b) != 2 || a != 9 || b != 87) return 5;
  return 0;
}

// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: field width on %d */
#include <stdio.h>
int main(void) {
  int a = 0;
  if (sscanf("1234", "%2d", &a) != 1 || a != 12) return 1;
  if (sscanf("-1234", "%3d", &a) != 1 || a != -12) return 2;
  /* the sign counts toward the width */
  if (sscanf("-1", "%2d", &a) != 1 || a != -1) return 3;
  /* a width that leaves no room for digits is a matching failure */
  if (sscanf("-1", "%1d", &a) != 0) return 4;
  /* leading white space is not counted against the width */
  if (sscanf("   12", "%2d", &a) != 1 || a != 12) return 5;
  /* width limits the digits, the rest stays in the input */
  if (sscanf("12345", "%3d", &a) != 1 || a != 123) return 6;
  if (sscanf("+5", "%2d", &a) != 1 || a != 5) return 7;
  return 0;
}

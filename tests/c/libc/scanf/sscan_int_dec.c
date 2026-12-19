// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0, c = 0, d = 0;
  /* basic decimal conversion, whitespace-separated */
  if (sscanf(" 12 -34 +56\t78\n90", "%d %d %d %d", &a, &b, &c, &d) != 4) return 1;
  if (a != 12 || b != -34 || c != 56 || d != 78) return 2;
  /* leading + and - */
  if (sscanf("-7", "%d", &a) != 1 || a != -7) return 3;
  if (sscanf("+7", "%d", &a) != 1 || a != 7) return 4;
  /* zero padded */
  if (sscanf("007", "%d", &a) != 1 || a != 7) return 5;
  if (sscanf("-007", "%d", &a) != 1 || a != -7) return 6;
  /* stops at first invalid character */
  if (sscanf("42x", "%d", &a) != 1 || a != 42) return 7;
  /* adjacent literal text between conversions */
  if (sscanf("1,2", "%d,%d", &a, &b) != 2 || a != 1 || b != 2) return 8;
  return 0;
}

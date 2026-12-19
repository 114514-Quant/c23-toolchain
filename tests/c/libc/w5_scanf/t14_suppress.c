// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: assignment-allocation suppression '*' */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  double d = 0.0;
  char s[16] = {0};
  char c = 0;
  if (sscanf("12 34", "%*d %d", &b) != 1 || b != 34) return 1;
  if (sscanf("ab 12", "%*s %d", &a) != 1 || a != 12) return 2;
  if (sscanf("2.5 7", "%*lf %d", &a) != 1 || a != 7) return 3;
  if (sscanf("ab42", "a%*c%d", &a) != 1 || a != 42) return 4;
  if (sscanf("ff 9", "%*x %d", &a) != 1 || a != 9) return 5;
  /* suppressed conversions do not count in the return value */
  if (sscanf("1 2 3", "%*d %*d %d", &a) != 1 || a != 3) return 6;
  if (sscanf("1 2", "%*d %*d") != 0) return 7;
  /* a suppressed conversion still fails on bad input */
  if (sscanf("x", "%*d") != 0) return 8;
  if (sscanf("", "%*d") != EOF) return 9;
  /* suppressed %s still consumes the field */
  if (sscanf("hello 5", "%*s %d", &a) != 1 || a != 5) return 10;
  return 0;
}

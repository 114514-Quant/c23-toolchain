// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0;
  char s[16] = {0};
  double d = 0.0;
  /* suppressed %s */
  if (sscanf("skip 42", "%*s %d", &a) != 1 || a != 42) return 1;
  /* suppressed %[...] */
  if (sscanf("abc123xyz", "%*[a-c]%d", &a) != 1 || a != 123) return 2;
  /* suppressed %c and %f */
  if (sscanf("ab1.5 7", "%*2c%*f %d", &a) != 1 || a != 7) return 3;
  /* suppressed conversion followed by %n */
  if (sscanf("hello 5", "%*s%n", &a) != 0 || a != 5) return 4;
  /* all conversions suppressed: 0, and the string was consumed */
  if (sscanf("1 2 3", "%*d %*d %*d", &a) != 0) return 5;
  return 0;
}

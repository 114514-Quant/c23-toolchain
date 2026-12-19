// FEATURES: libc.stdio.sscanf libc.stdio.EOF
/* C23 7.21.6.2p19: return values, EOF and matching failures */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  char buf[16];
  char c = 0;
  /* input failure at the first conversion gives EOF */
  if (sscanf("", "%d", &a) != EOF) return 1;
  if (sscanf("   ", "%d", &a) != EOF) return 2;
  if (sscanf("   ", "%s", buf) != EOF) return 3;
  if (sscanf("", "%c", &c) != EOF) return 4;
  if (sscanf("", "%[a-z]", buf) != EOF) return 5;
  if (sscanf("", "%d,%d", &a, &b) != EOF) return 6;
  /* a matching failure at the first conversion gives 0 */
  if (sscanf("abc", "%d", &a) != 0) return 7;
  if (sscanf("9x", "%[a-z]", buf) != 0) return 8;
  if (sscanf("x", "%%", &a) != 0) return 9;
  /* partial success */
  if (sscanf("12", "%d %d", &a, &b) != 1) return 10;
  if (sscanf("12 x", "%d %d", &a, &b) != 1) return 11;
  if (sscanf("12 34", "%d %d", &a, &b) != 2) return 12;
  if (sscanf("12-34", "%d-%d", &a, &b) != 2) return 13;
  /* the second %d skips the space and reads the minus sign */
  if (sscanf("12 -34", "%d%d", &a, &b) != 2 || a != 12 || b != -34) return 14;
  return 0;
}

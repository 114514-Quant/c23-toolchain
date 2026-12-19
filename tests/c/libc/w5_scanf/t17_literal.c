// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: ordinary characters and %% must match exactly */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  if (sscanf("a=1", "a=%d", &a) != 1 || a != 1) return 1;
  if (sscanf("x", "x") != 0) return 2;
  if (sscanf("", "x") != EOF) return 3;
  if (sscanf("a", "ab") != EOF) return 4;
  if (sscanf("ab", "ab") != 0) return 5;
  if (sscanf("ab", "ax") != 0) return 6;
  /* %% matches a single % */
  if (sscanf("%", "%%") != 0) return 7;
  if (sscanf("x", "%%") != 0) return 8;
  if (sscanf("100%", "%d%%", &a) != 1 || a != 100) return 8;
  /* a literal may sit between conversions */
  if (sscanf("12,34", "%d,%d", &a, &b) != 2 || a != 12 || b != 34) return 9;
  /* a literal mismatch after a successful conversion stops the scan */
  if (sscanf("12 x", "%d y", &a) != 1 || a != 12) return 10;
  return 0;
}

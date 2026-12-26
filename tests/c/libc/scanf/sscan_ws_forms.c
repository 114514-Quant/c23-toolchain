// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* every whitespace character counts as a separator */
  if (sscanf("1\t2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 1;
  if (sscanf("1\n2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 2;
  if (sscanf("1\v2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 3;
  if (sscanf("1\f2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 4;
  if (sscanf("1\r2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 5;
  /* a whitespace directive matches zero or more whitespace characters */
  if (sscanf("1      2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 6;
  /* conversions themselves skip leading whitespace */
  if (sscanf("   3   4", "%d%d", &a, &b) != 2 || a != 3 || b != 4) return 7;
  return 0;
}

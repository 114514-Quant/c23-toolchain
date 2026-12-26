// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, n = -1;
  /* %n reports exactly where the scan stopped; trailing input is untouched */
  if (sscanf("123 rest", "%d%n", &a, &n) != 1) return 1;
  if (a != 123 || n != 3) return 2;
  /* the same input scanned with a trailing directive in the format */
  if (sscanf("123 rest", "%d rest", &a) != 1 || a != 123) return 3;
  /* trailing whitespace in the format may match nothing */
  if (sscanf("123", "%d ", &a) != 1 || a != 123) return 4;
  return 0;
}

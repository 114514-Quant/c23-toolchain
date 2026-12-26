// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0, n = -1;
  /* %n records the number of characters consumed so far */
  if (sscanf("123 456", "%d %d%n", &a, &b, &n) != 2) return 1;
  if (a != 123 || b != 456) return 2;
  if (n != 7) return 3; /* "123 456" is 7 characters */
  /* %n after a suppressed conversion */
  n = -1;
  if (sscanf("  42", "%d%n", &a, &n) != 1 || a != 42 || n != 4) return 4;
  /* %n is not counted in the return value */
  if (sscanf("5", "%d%n", &a, &n) != 1 || a != 5 || n != 1) return 5;
  /* %n with no preceding conversion */
  n = -1;
  if (sscanf("abc", " %n", &n) != 0 || n != 0) return 6;
  /* %n is not updated when the following conversion fails */
  n = -1;
  if (sscanf("12 x", "%d%n%d", &a, &n, &b) != 1) return 7;
  if (n != 2) return 8;
  return 0;
}

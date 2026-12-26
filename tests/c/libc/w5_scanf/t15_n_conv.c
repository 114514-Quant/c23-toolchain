// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %n records the number of characters consumed */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0, n = -1;
  short h = -1;
  long l = -1;
  if (sscanf("123 456", "%d %d%n", &a, &b, &n) != 2) return 1;
  if (a != 123 || b != 456) return 2;
  if (n != 7) return 3;
  /* %n is never counted in the return value */
  if (sscanf("5", "%d%n", &a, &n) != 1 || a != 5 || n != 1) return 4;
  /* %n after a literal */
  n = -1;
  if (sscanf("abc 12", "abc %n", &n) != 0 || n != 4) return 5;
  /* %n with no input consumed */
  n = -1;
  if (sscanf("", "%n", &n) != 0 || n != 0) return 6;
  /* %n is not updated when a later conversion fails */
  n = -1;
  if (sscanf("12 x", "%d%n%d", &a, &n, &b) != 1) return 7;
  if (n != 2) return 8;
  /* %hn stores a short */
  if (sscanf("12 34", "%d %hn", &a, &h) != 1 || a != 12 || h != 3) return 9;
  /* %ln stores a long */
  if (sscanf("12 34", "%d %ln", &a, &l) != 1 || a != 12 || l != 3) return 10;
  return 0;
}

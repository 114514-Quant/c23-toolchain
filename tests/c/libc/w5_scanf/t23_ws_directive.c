// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: white space in the format matches any input white space */
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  char c1 = 0, c2 = 0;
  if (sscanf("  12", " %d", &a) != 1 || a != 12) return 1;
  if (sscanf("12   34", "%d %d", &a, &b) != 2 || a != 12 || b != 34) return 2;
  if (sscanf("12\n34", "%d %d", &a, &b) != 2) return 3;
  if (sscanf("1 , 2", "%d , %d", &a, &b) != 2) return 3;
  if (sscanf("x y", "%c %c", &c1, &c2) != 2 || c1 != 'x' || c2 != 'y') return 4;
  /* a directive matches even when no white space is present */
  if (sscanf("12", "%d %d", &a, &b) != 1) return 5;
  /* a trailing directive does not consume anything */
  if (sscanf("42", "%d ", &a) != 1 || a != 42) return 6;
  return 0;
}

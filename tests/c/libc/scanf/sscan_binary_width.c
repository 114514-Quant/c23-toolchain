// FEATURES: libc.stdio.sscanf
// ORACLE: none
// C23 %b with a field width; glibc 2.34 has no %b, hand-verified.
#include <stdio.h>
int main(void) {
  unsigned u = 0;
  int a = 0;
  /* width limits the number of binary digits consumed */
  if (sscanf("1011101", "%4b", &u) != 1 || u != 11u) return 1;
  /* the remaining input is still available */
  if (sscanf("1011101", "%4b%d", &u, &a) != 2) return 2;
  if (u != 11u) return 3;
  if (a != 101) return 4;
  /* width 1 */
  if (sscanf("10", "%1b%d", &u, &a) != 2 || u != 1u || a != 0) return 5;
  return 0;
}

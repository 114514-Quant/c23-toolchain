// FEATURES: libc.stdio.sscanf
// ORACLE: none
/* C23 7.21.6.2: %i accepts the 0b/0B binary prefix (new in C23;
 * glibc < 2.38 lacks it, so the oracle is the standard text). */
// ORACLE: none
#include <stdio.h>
int main(void) {
  int a = 0;
  if (sscanf("0b101", "%i", &a) != 1 || a != 5) return 1;
  if (sscanf("0B101", "%i", &a) != 1 || a != 5) return 2;
  if (sscanf("-0b11", "%i", &a) != 1 || a != -3) return 3;
  /* 0b with no binary digit after it contributes 0 */
  if (sscanf("0b2", "%i", &a) != 1 || a != 0) return 4;
  return 0;
}

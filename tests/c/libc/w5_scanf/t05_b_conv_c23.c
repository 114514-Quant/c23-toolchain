// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %b matches a binary integer (new in C23;
 * glibc < 2.39 lacks it, so the oracle is the standard text). */
// ORACLE: none
#include <stdio.h>
int main(void) {
  unsigned int u = 0;
  if (sscanf("1010", "%b", &u) != 1 || u != 10u) return 1;
  if (sscanf("0b1010", "%b", &u) != 1 || u != 10u) return 2;
  if (sscanf("11111111", "%b", &u) != 1 || u != 255u) return 3;
  /* 2 is not a binary digit: matching failure */
  if (sscanf("2", "%b", &u) != 0) return 4;
  /* stops at the first invalid digit */
  if (sscanf("101x", "%b", &u) != 1 || u != 5u) return 5;
  if (sscanf("1", "%b", &u) != 1 || u != 1u) return 6;
  return 0;
}

// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %B also matches a binary integer (new in C23;
 * glibc < 2.39 lacks it, so the oracle is the standard text). */
// ORACLE: none
#include <stdio.h>
int main(void) {
  unsigned int u = 0;
  if (sscanf("1010", "%B", &u) != 1 || u != 10u) return 1;
  if (sscanf("0b11", "%B", &u) != 1 || u != 3u) return 2;
  if (sscanf("11", "%B", &u) != 1 || u != 3u) return 3;
  return 0;
}

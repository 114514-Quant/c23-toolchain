// FEATURES: libc.stdio.sscanf
// ORACLE: none
// C23 %b: matches an optionally signed binary integer (strtoull base 2).
// glibc 2.34 has no %b, so this test is hand-verified against C23 7.21.6.2.
#include <stdio.h>
int main(void) {
  unsigned u = 0;
  unsigned long long ull = 0;
  /* plain binary digits */
  if (sscanf("1010", "%b", &u) != 1 || u != 10u) return 1;
  if (sscanf("11111111", "%b", &u) != 1 || u != 255u) return 2;
  if (sscanf("0", "%b", &u) != 1 || u != 0u) return 3;
  /* leading whitespace is skipped */
  if (sscanf("  1", "%b", &u) != 1 || u != 1u) return 4;
  /* a non-binary first character is a matching failure */
  if (sscanf("2", "%b", &u) != 0) return 5;
  /* length modifier */
  if (sscanf("101", "%llb", &ull) != 1 || ull != 5ull) return 6;
  /* stops at the first non-binary digit */
  if (sscanf("1012", "%b", &u) != 1 || u != 5u) return 7;
  return 0;
}

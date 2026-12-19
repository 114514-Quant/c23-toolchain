// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %c conversion */
#include <stdio.h>
int main(void) {
  char c1 = 0, c2 = 0, s[8] = {0};
  if (sscanf("ab", "%c", &c1) != 1 || c1 != 'a') return 1;
  /* %c does not skip white space */
  if (sscanf(" x", "%c", &c1) != 1 || c1 != ' ') return 2;
  /* a width reads exactly that many characters */
  if (sscanf("ab", "%2c", s) != 1 || s[0] != 'a' || s[1] != 'b') return 3;
  if (sscanf("a b", "%2c", s) != 1 || s[0] != 'a' || s[1] != ' ') return 4;
  if (sscanf("abc", "%1c", s) != 1 || s[0] != 'a') return 5;
  /* two conversions */
  if (sscanf("xy", "%c%c", &c1, &c2) != 2 || c1 != 'x' || c2 != 'y') return 6;
  /* input failure on empty input */
  if (sscanf("", "%c", &c1) != EOF) return 7;
  /* suppressed */
  if (sscanf("ab", "%*c%c", &c1) != 1 || c1 != 'b') return 8;
  return 0;
}

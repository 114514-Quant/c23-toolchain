// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  char c1 = 0, c2 = 0, buf[8] = {0};
  /* %c does not skip whitespace; a space in the format does */
  if (sscanf(" a", " %c", &c1) != 1 || c1 != 'a') return 1;
  if (sscanf("a b", "%c%c", &c1, &c2) != 2 || c1 != 'a' || c2 != ' ') return 2;
  /* width with %c reads exactly that many characters */
  if (sscanf("abcd", "%2c", buf) != 1) return 3;
  if (buf[0] != 'a' || buf[1] != 'b') return 4;
  /* suppressed %c */
  if (sscanf("xy", "%*c%c", &c1) != 1 || c1 != 'y') return 5;
  /* without a space in the format, %c reads the space itself */
  if (sscanf("  x", "%c", &c1) != 1 || c1 != ' ') return 6;
  return 0;
}

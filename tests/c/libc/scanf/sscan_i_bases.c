// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0, c = 0, d = 0;
  /* %i honours 0x and 0 prefixes */
  if (sscanf("0x1f", "%i", &a) != 1 || a != 31) return 1;
  if (sscanf("017", "%i", &a) != 1 || a != 15) return 2;
  if (sscanf("42", "%i", &a) != 1 || a != 42) return 3;
  if (sscanf("-0x10", "%i", &a) != 1 || a != -16) return 4;
  /* mixed in one call */
  if (sscanf("0x10 010 10", "%i%i%i", &a, &b, &c) != 3) return 5;
  if (a != 16 || b != 8 || c != 10) return 6;
  /* %x accepts the 0x prefix too */
  if (sscanf("0xff", "%x", &a) != 1 || a != 255) return 7;
  /* %o accepts a 0 prefix */
  if (sscanf("017", "%o", &a) != 1 || a != 15) return 8;
  /* uppercase hex digits */
  if (sscanf("0XAB", "%i", &a) != 1 || a != 171) return 9;
  return 0;
}

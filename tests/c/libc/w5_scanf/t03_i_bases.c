// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %i auto-detects the base like strtol with base 0 */
#include <stdio.h>
int main(void) {
  int a = 0;
  if (sscanf("0x1f", "%i", &a) != 1 || a != 31) return 1;
  if (sscanf("0X1F", "%i", &a) != 1 || a != 31) return 2;
  /* leading 0 means octal */
  if (sscanf("010", "%i", &a) != 1 || a != 8) return 3;
  if (sscanf("0177", "%i", &a) != 1 || a != 127) return 4;
  /* 8 is not an octal digit: only the leading 0 converts */
  if (sscanf("018", "%i", &a) != 1 || a != 1) return 5;
  if (sscanf("10", "%i", &a) != 1 || a != 10) return 6;
  if (sscanf("-0x10", "%i", &a) != 1 || a != -16) return 7;
  if (sscanf("0", "%i", &a) != 1 || a != 0) return 8;
  /* a bare 0x prefix contributes 0 */
  if (sscanf("0x", "%i", &a) != 1 || a != 0) return 9;
  if (sscanf("0b", "%i", &a) != 1 || a != 0) return 10;
  return 0;
}

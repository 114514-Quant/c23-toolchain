// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 1;
  unsigned u = 1;
  /* zero in every base */
  if (sscanf("0", "%d", &a) != 1 || a != 0) return 1;
  if (sscanf("-0", "%d", &a) != 1 || a != 0) return 2;
  if (sscanf("+0", "%d", &a) != 1 || a != 0) return 3;
  if (sscanf("0x0", "%i", &a) != 1 || a != 0) return 4;
  if (sscanf("00", "%i", &a) != 1 || a != 0) return 5;
  if (sscanf("0", "%x", &u) != 1 || u != 0u) return 6;
  /* "0x" with no digits: %x reads the lone 0, 'x' is left */
  if (sscanf("0x", "%x", &u) != 1 || u != 0u) return 7;
  return 0;
}

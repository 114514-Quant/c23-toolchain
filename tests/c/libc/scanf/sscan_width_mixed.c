// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned u = 0;
  int a = 0;
  /* width with %u */
  if (sscanf("12345", "%3u", &u) != 1 || u != 123u) return 1;
  if (sscanf("12345", "%3u%u", &u, &u) != 2 || u != 45u) return 2;
  /* width with %x: the 0x prefix counts toward the width */
  if (sscanf("0xff", "%2x", &a) != 1 || a != 0) return 3;
  if (sscanf("0xff", "%3x", &a) != 1 || a != 15) return 4;
  if (sscanf("0xff", "%4x", &a) != 1 || a != 255) return 5;
  /* width with %i */
  if (sscanf("-123", "%2i", &a) != 1 || a != -1) return 6;
  return 0;
}

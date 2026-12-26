// FEATURES: libc.stdio.sscanf
/* C23 7.21.6.2: %u %o %x %X */
#include <stdio.h>
int main(void) {
  unsigned int u = 0;
  if (sscanf("42", "%u", &u) != 1 || u != 42u) return 1;
  /* a minus sign is allowed and gives the negative wrap */
  if (sscanf("-1", "%u", &u) != 1 || u != 4294967295u) return 2;
  if (sscanf("777", "%o", &u) != 1 || u != 0777u) return 3;
  if (sscanf("8", "%o", &u) != 0) return 4;
  if (sscanf("ff", "%x", &u) != 1 || u != 255u) return 5;
  if (sscanf("FF", "%X", &u) != 1 || u != 255u) return 6;
  if (sscanf("0x1f", "%x", &u) != 1 || u != 31u) return 7;
  if (sscanf("0X1F", "%x", &u) != 1 || u != 31u) return 8;
  /* 0x with no hex digit after it contributes 0 */
  if (sscanf("0xg", "%x", &u) != 1 || u != 0u) return 9;
  /* stops at the first invalid hex digit */
  if (sscanf("ffg", "%x", &u) != 1 || u != 255u) return 10;
  if (sscanf("  2a", "%x", &u) != 1 || u != 42u) return 11;
  return 0;
}

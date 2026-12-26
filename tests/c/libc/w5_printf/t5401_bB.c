/* C23 7.21.6.1: %b and %B with width, precision and # flag */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%#b", 0u);
  if (r != 1 || b[0] != '0')
    return 1;
  r = snprintf(b, sizeof b, "%#b", 1u);
  if (r != 3 || b[0] != '0' || b[1] != 'b' || b[2] != '1')
    return 2;
  r = snprintf(b, sizeof b, "%#B", 1u);
  if (r != 3 || b[0] != '0' || b[1] != 'B' || b[2] != '1')
    return 3;
  r = snprintf(b, sizeof b, "%.12b", 5u);
  if (r != 12)
    return 4;
  r = snprintf(b, sizeof b, "%12b", 5u);
  if (r != 12)
    return 5;
  r = snprintf(b, sizeof b, "%-12b|", 5u);
  if (r != 13)
    return 6;
  r = snprintf(b, sizeof b, "%#014b", 5u);
  if (r != 14)
    return 7;
  r = snprintf(b, sizeof b, "%08b", 5u);
  if (r != 8)
    return 8;
  return 0;
}

/* C23 7.21.6.1: %b with length modifiers hh, h, l, ll, w8 */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stdio.h>
#include <stdint.h>
int main(void) {
  char b[80];
  int r;
  r = snprintf(b, sizeof b, "%hhb", 0x1ff);
  if (r != 8)
    return 1;
  r = snprintf(b, sizeof b, "%hhb", 0x100);
  if (r != 1 || b[0] != '0')
    return 2;
  r = snprintf(b, sizeof b, "%hb", 0x12345);
  if (r != 14)
    return 3;
  r = snprintf(b, sizeof b, "%llb", 0xffffffffffffffffULL);
  if (r != 64)
    return 4;
  r = snprintf(b, sizeof b, "%lb", 0u);
  if (r != 1 || b[0] != '0')
    return 5;
  r = snprintf(b, sizeof b, "%wb", (uint8_t)5);
  if (r != 3 || b[0] != '1' || b[1] != '0' || b[2] != '1')
    return 6;
  return 0;
}

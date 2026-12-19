/* C23 7.21.6.1: w8, w16, w32, w64 length modifiers, unsigned conversions */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <stdint.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] == b[i]; i++)
    if (a[i] == 0)
      return 1;
  return 0;
}

int main(void) {
  char b[80];
  int r;
  r = snprintf(b, sizeof b, "%w8u", (uint8_t)200);
  if (r != 3 || !eq(b, "200"))
    return 1;
  r = snprintf(b, sizeof b, "%w8x", (uint8_t)0xff);
  if (r != 2 || !eq(b, "ff"))
    return 2;
  r = snprintf(b, sizeof b, "%w16u", (uint16_t)65535);
  if (r != 5 || !eq(b, "65535"))
    return 3;
  r = snprintf(b, sizeof b, "%w16x", (uint16_t)0xabcd);
  if (r != 4 || !eq(b, "abcd"))
    return 4;
  r = snprintf(b, sizeof b, "%w32u", UINT32_MAX);
  if (r != 10 || !eq(b, "4294967295"))
    return 5;
  r = snprintf(b, sizeof b, "%w64u", UINT64_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 6;
  r = snprintf(b, sizeof b, "%w64o", (uint64_t)8);
  if (r != 2 || !eq(b, "10"))
    return 7;
  r = snprintf(b, sizeof b, "%w64X", (uint64_t)0xabc);
  if (r != 3 || !eq(b, "ABC"))
    return 8;
  return 0;
}

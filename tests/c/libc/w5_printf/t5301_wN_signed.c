/* C23 7.21.6.1: w8, w16, w32, w64 length modifiers, signed conversions */
// FEATURES: libc.stdio.snprintf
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
  r = snprintf(b, sizeof b, "%w8d", (int8_t)-128);
  if (r != 4 || !eq(b, "-128"))
    return 1;
  r = snprintf(b, sizeof b, "%w8d", (int8_t)127);
  if (r != 3 || !eq(b, "127"))
    return 2;
  r = snprintf(b, sizeof b, "%w16d", (int16_t)-32768);
  if (r != 6 || !eq(b, "-32768"))
    return 3;
  r = snprintf(b, sizeof b, "%w16d", (int16_t)32767);
  if (r != 5 || !eq(b, "32767"))
    return 4;
  r = snprintf(b, sizeof b, "%w32d", INT32_MIN);
  if (r != 11 || !eq(b, "-2147483648"))
    return 5;
  r = snprintf(b, sizeof b, "%w32d", INT32_MAX);
  if (r != 10 || !eq(b, "2147483647"))
    return 6;
  r = snprintf(b, sizeof b, "%w64d", INT64_MIN);
  if (r != 20 || !eq(b, "-9223372036854775808"))
    return 7;
  r = snprintf(b, sizeof b, "%w64d", INT64_MAX);
  if (r != 19 || !eq(b, "9223372036854775807"))
    return 8;
  r = snprintf(b, sizeof b, "%w8i", (int8_t)-5);
  if (r != 2 || !eq(b, "-5"))
    return 9;
  return 0;
}

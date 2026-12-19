/* C23 7.21.6.1: wN length modifiers combined with flags, width, # and b */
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
  r = snprintf(b, sizeof b, "%016w64x", (uint64_t)0x123);
  if (r != 16 || !eq(b, "0000000000000123"))
    return 1;
  r = snprintf(b, sizeof b, "%-8w64d|", (int64_t)42);
  if (r != 9 || !eq(b, "42      |"))
    return 2;
  r = snprintf(b, sizeof b, "%+w8d", (int8_t)7);
  if (r != 2 || !eq(b, "+7"))
    return 3;
  r = snprintf(b, sizeof b, "%#w32x", (uint32_t)0x1ab);
  if (r != 5 || !eq(b, "0x1ab"))
    return 4;
  r = snprintf(b, sizeof b, "%w64b", (uint64_t)5u);
  if (r != 3 || !eq(b, "101"))
    return 5;
  return 0;
}

/* C23 7.21.6.1: %u, %o, %x with unsigned extremes */
// FEATURES: libc.stdio.snprintf libc.limits.UINT_MAX
// MODE: run
#include <stdio.h>
#include <limits.h>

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
  r = snprintf(b, sizeof b, "%u", 0u);
  if (r != 1 || !eq(b, "0"))
    return 1;
  r = snprintf(b, sizeof b, "%u", UINT_MAX);
  if (r != 10 || !eq(b, "4294967295"))
    return 2;
  r = snprintf(b, sizeof b, "%u", -1);
  if (r != 10 || !eq(b, "4294967295"))
    return 3;
  r = snprintf(b, sizeof b, "%o", 0u);
  if (r != 1 || !eq(b, "0"))
    return 4;
  r = snprintf(b, sizeof b, "%o", UINT_MAX);
  if (r != 11 || !eq(b, "37777777777"))
    return 5;
  r = snprintf(b, sizeof b, "%x", UINT_MAX);
  if (r != 8 || !eq(b, "ffffffff"))
    return 6;
  r = snprintf(b, sizeof b, "%X", 0x12345678u);
  if (r != 8 || !eq(b, "12345678"))
    return 7;
  r = snprintf(b, sizeof b, "%lu", ULONG_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 8;
  r = snprintf(b, sizeof b, "%lo", ULONG_MAX);
  if (r != 22 || !eq(b, "1777777777777777777777"))
    return 9;
  r = snprintf(b, sizeof b, "%lx", ULONG_MAX);
  if (r != 16 || !eq(b, "ffffffffffffffff"))
    return 10;
  r = snprintf(b, sizeof b, "%#lo", ULONG_MAX);
  if (r != 23 || !eq(b, "01777777777777777777777"))
    return 11;
  return 0;
}

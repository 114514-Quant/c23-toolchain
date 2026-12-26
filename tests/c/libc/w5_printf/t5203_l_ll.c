/* C23 7.21.6.1: l and ll length modifiers with d, u, x, o */
// FEATURES: libc.stdio.printf libc.limits.LONG_MIN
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
  r = snprintf(b, sizeof b, "%ld", LONG_MIN);
  if (r != 20 || !eq(b, "-9223372036854775808"))
    return 1;
  r = snprintf(b, sizeof b, "%ld", LONG_MAX);
  if (r != 19 || !eq(b, "9223372036854775807"))
    return 2;
  r = snprintf(b, sizeof b, "%lu", ULONG_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 3;
  r = snprintf(b, sizeof b, "%lld", LLONG_MIN);
  if (r != 20 || !eq(b, "-9223372036854775808"))
    return 4;
  r = snprintf(b, sizeof b, "%llu", ULLONG_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 5;
  r = snprintf(b, sizeof b, "%llx", ULONG_MAX);
  if (r != 16 || !eq(b, "ffffffffffffffff"))
    return 6;
  r = snprintf(b, sizeof b, "%llo", ULONG_MAX);
  if (r != 22 || !eq(b, "1777777777777777777777"))
    return 7;
  r = snprintf(b, sizeof b, "%lx", 0xdeadbeeful);
  if (r != 8 || !eq(b, "deadbeef"))
    return 8;
  return 0;
}

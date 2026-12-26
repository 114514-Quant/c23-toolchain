/* C23 7.21.6.1: j, z, t length modifiers */
// FEATURES: libc.stdio.snprintf libc.stdint.SIZE_MAX
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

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
  r = snprintf(b, sizeof b, "%jd", INTMAX_MIN);
  if (r != 20 || !eq(b, "-9223372036854775808"))
    return 1;
  r = snprintf(b, sizeof b, "%jd", INTMAX_MAX);
  if (r != 19 || !eq(b, "9223372036854775807"))
    return 2;
  r = snprintf(b, sizeof b, "%ju", UINTMAX_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 3;
  r = snprintf(b, sizeof b, "%zu", SIZE_MAX);
  if (r != 20 || !eq(b, "18446744073709551615"))
    return 4;
  r = snprintf(b, sizeof b, "%zu", (size_t)0);
  if (r != 1 || !eq(b, "0"))
    return 5;
  r = snprintf(b, sizeof b, "%td", (ptrdiff_t)-12345);
  if (r != 6 || !eq(b, "-12345"))
    return 6;
  r = snprintf(b, sizeof b, "%tu", (ptrdiff_t)6789);
  if (r != 4 || !eq(b, "6789"))
    return 7;
  r = snprintf(b, sizeof b, "%zx", (size_t)0xabcdef);
  if (r != 6 || !eq(b, "abcdef"))
    return 8;
  return 0;
}

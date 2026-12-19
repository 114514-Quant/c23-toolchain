// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

static int eq(const char *a, const char *b) {
  unsigned i;
  for (i = 0; a[i] && b[i] == a[i]; i++)
    ;
  return a[i] == b[i];
}

int main(void) {
  char b[64];
  int r;
  r = snprintf(b, sizeof b, "%jd", (intmax_t)-1);
  if (r != 2 || !eq(b, "-1")) return 1;
  r = snprintf(b, sizeof b, "%jd", (intmax_t)(-9223372036854775807LL - 1));
  if (r != 20 || !eq(b, "-9223372036854775808")) return 2;
  r = snprintf(b, sizeof b, "%ju", (uintmax_t)18446744073709551615ULL);
  if (r != 20 || !eq(b, "18446744073709551615")) return 3;
  r = snprintf(b, sizeof b, "%jx", (uintmax_t)0xffffffffffffffffULL);
  if (r != 16 || !eq(b, "ffffffffffffffff")) return 4;
  r = snprintf(b, sizeof b, "%jo", (uintmax_t)255);
  if (r != 3 || !eq(b, "377")) return 5;
  r = snprintf(b, sizeof b, "%zu", (size_t)0);
  if (r != 1 || !eq(b, "0")) return 6;
  r = snprintf(b, sizeof b, "%zu", (size_t)1234567890123456789u);
  if (r != 19 || !eq(b, "1234567890123456789")) return 7;
  r = snprintf(b, sizeof b, "%zx", (size_t)0xabcdef);
  if (r != 6 || b[0] != 'a' || b[1] != 'b') return 8;
  r = snprintf(b, sizeof b, "%zd", (ptrdiff_t)-123);
  if (r != 4 || !eq(b, "-123")) return 9;
  r = snprintf(b, sizeof b, "%tx", (ptrdiff_t)255);
  if (r != 2 || !eq(b, "ff")) return 10;
  return 0;
}

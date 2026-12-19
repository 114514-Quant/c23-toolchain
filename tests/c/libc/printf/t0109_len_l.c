// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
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
  r = snprintf(b, sizeof b, "%ld", -1L);
  if (r != 2 || !eq(b, "-1")) return 1;
  r = snprintf(b, sizeof b, "%ld", 9223372036854775807L);
  if (r != 19 || !eq(b, "9223372036854775807")) return 2;
  r = snprintf(b, sizeof b, "%ld", (-9223372036854775807L - 1));
  if (r != 20 || !eq(b, "-9223372036854775808")) return 3;
  r = snprintf(b, sizeof b, "%lu", 18446744073709551615UL);
  if (r != 20 || !eq(b, "18446744073709551615")) return 4;
  r = snprintf(b, sizeof b, "%lx", 0x123456789abcdef0UL);
  if (r != 16 || !eq(b, "123456789abcdef0")) return 5;
  r = snprintf(b, sizeof b, "%lX", 0xabcdefUL);
  if (r != 6 || !eq(b, "ABCDEF")) return 6;
  r = snprintf(b, sizeof b, "%lo", 0755UL);
  if (r != 3 || !eq(b, "755")) return 7;
  r = snprintf(b, sizeof b, "%lu", 0UL);
  if (r != 1 || !eq(b, "0")) return 8;
  r = snprintf(b, sizeof b, "%lx", 0xffffffffffffffffUL);
  if (r != 16 || !eq(b, "ffffffffffffffff")) return 9;
  return 0;
}

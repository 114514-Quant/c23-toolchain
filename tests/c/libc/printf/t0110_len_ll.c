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
  r = snprintf(b, sizeof b, "%lld", -1LL);
  if (r != 2 || !eq(b, "-1")) return 1;
  r = snprintf(b, sizeof b, "%lld", (-9223372036854775807LL - 1));
  if (r != 20 || !eq(b, "-9223372036854775808")) return 2;
  r = snprintf(b, sizeof b, "%lld", 9223372036854775807LL);
  if (r != 19 || !eq(b, "9223372036854775807")) return 3;
  r = snprintf(b, sizeof b, "%llu", 18446744073709551615ULL);
  if (r != 20 || !eq(b, "18446744073709551615")) return 4;
  r = snprintf(b, sizeof b, "%llx", 0xffffffffffffffffULL);
  if (r != 16 || !eq(b, "ffffffffffffffff")) return 5;
  r = snprintf(b, sizeof b, "%llX", 0xdeadbeefcafeULL);
  if (r != 12 || b[0] != 'D') return 6;
  r = snprintf(b, sizeof b, "%llo", 255ULL);
  if (r != 3 || b[0] != '3' || b[1] != '7' || b[2] != '7') return 7;
  r = snprintf(b, sizeof b, "%llu", 0ULL);
  if (r != 1 || b[0] != '0') return 8;
  return 0;
}

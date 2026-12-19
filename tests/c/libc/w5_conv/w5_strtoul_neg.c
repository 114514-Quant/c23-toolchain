// FEATURES: libc.stdlib.strtoul libc.stdlib.strtoull
// EXIT: 0
// C23 7.24.1.7: for strtoul/strtoull a minus sign negates the value in
// unsigned arithmetic (modulo 2^N).
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "-1"; if (strtoul(s, &e, 10) != ULONG_MAX || e != s + 2) return 1;
  s = "-2"; if (strtoul(s, &e, 10) != ULONG_MAX - 1) return 2;
  s = "  -42"; if (strtoul(s, &e, 10) != (unsigned long)-42) return 3;
  s = "-1"; if (strtoull(s, &e, 10) != ULLONG_MAX) return 4;
  s = "-0"; if (strtoull(s, &e, 10) != 0) return 5;
  s = "+1"; if (strtoul(s, &e, 10) != 1) return 6;
  s = "-1"; if (strtoul(s, &e, 16) != ULONG_MAX) return 7; /* -0x1 */
  s = "-18446744073709551615";
  if (strtoull(s, &e, 10) != 1ULL) return 8; /* -(2^64-1) mod 2^64 */
  return 0;
}

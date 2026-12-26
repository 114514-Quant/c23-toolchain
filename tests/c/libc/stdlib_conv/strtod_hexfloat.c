// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>
static int bits(const char *s, uint64_t want, int want_range) {
  uint64_t u;
  double d;
  errno = 0;
  d = strtod(s, 0);
  memcpy(&u, &d, 8);
  return u == want && (errno == ERANGE) == want_range;
}
int main(void) {
  const char *s;
  char *e;
  if (!bits("0x1.8p0", 0x3FF8000000000000ULL, 0)) return 1;
  if (!bits("0x1p-1", 0x3FE0000000000000ULL, 0)) return 2;
  if (!bits("0X1P-1", 0x3FE0000000000000ULL, 0)) return 3;
  if (!bits("0x.8p1", 0x3FF0000000000000ULL, 0)) return 4;
  if (!bits("0x10p4", 0x4070000000000000ULL, 0)) return 5;
  if (!bits("0x1p+2", 0x4010000000000000ULL, 0)) return 6;
  if (!bits("0x0p0", 0x0000000000000000ULL, 0)) return 7;
  if (!bits("0x1p-1074", 0x0000000000000001ULL, 0)) return 8;  /* exact subnormal */
  if (!bits("0x1p-1075", 0x0000000000000000ULL, 1)) return 9; /* tie -> 0, inexact */
  if (!bits("0x1p-1073", 0x0000000000000002ULL, 0)) return 10;
  if (!bits("0x1p1024", 0x7FF0000000000000ULL, 1)) return 11;
  if (!bits("0x1.fffffffffffffp1023", 0x7FEFFFFFFFFFFFFFULL, 0)) return 12;
  s = "0x";
  if (strtod(s, &e) != 0.0 || e != s + 1) return 13;
  s = "0x1p";
  if (strtod(s, &e) != 1.0 || e != s + 3) return 14;
  s = "0xp1";
  if (strtod(s, &e) != 0.0 || e != s + 1) return 15;
  return 0;
}

/* C23 7.24.1.8: hexadecimal subject sequences (0x hex digits, optional '.',
 * binary exponent p/P). */
// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <errno.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int bits(double d, uint64_t want) {
  uint64_t u;
  memcpy(&u, &d, 8);
  return u == want;
}
int main(void) {
  char *e;
  const char *s;
  s = "0x1p0";
  if (strtod(s, &e) != 1.0 || e != s + 5) return 1;
  if (strtod("0x1.8p1", 0) != 3.0) return 2;
  if (strtod("0x.8p0", 0) != 0.5) return 3;
  if (strtod("0x10.1p0", 0) != 16.0625) return 4;
  if (strtod("0X1P4", 0) != 16.0) return 5;
  if (strtod("0x1p-1", 0) != 0.5) return 6;
  if (strtod("-0x1p0", 0) != -1.0) return 7;
  /* min subnormal, exact */
  errno = 0;
  if (!bits(strtod("0x1p-1074", 0), 1ULL) || errno != 0) return 8;
  /* 2^1023, exact */
  errno = 0;
  if (!bits(strtod("0x1p1023", 0), 0x7FE0000000000000ULL) || errno != 0) return 9;
  /* overflow */
  errno = 0;
  if (!isinf(strtod("0x1p1024", 0)) || errno != ERANGE) return 10;
  return 0;
}

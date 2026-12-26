// FEATURES: libc.stdlib.strtod libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
static int bits(const char *s, uint64_t want, int want_range) {
  uint64_t u;
  double d;
  errno = 0;
  d = strtod(s, 0);
  memcpy(&u, &d, 8);
  return u == want && (errno == ERANGE) == want_range;
}
int main(void) {
  if (!bits("2.2250738585072014e-308", 0x0010000000000000ULL, 0)) return 1; /* DBL_MIN, exact */
  if (!bits("2.2250738585072011e-308", 0x000FFFFFFFFFFFFFULL, 1)) return 2; /* largest subnormal, inexact */
  if (!bits("1e-320", 0x00000000000007E8ULL, 1)) return 3;
  if (!bits("1e-310", 0x000012688B70E62BULL, 1)) return 4;
  if (!bits("5e-324", 0x0000000000000001ULL, 1)) return 5;  /* -> 2^-1074, inexact */
  if (!bits("1e-323", 0x0000000000000002ULL, 1)) return 6;
  if (!bits("1e-324", 0x0000000000000000ULL, 1)) return 7;  /* -> 0, inexact */
  if (!bits("1e-308", 0x000730D67819E8D2ULL, 1)) return 8;
  return 0;
}

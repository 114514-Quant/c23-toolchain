// FEATURES: libc.stdlib.strtod libc.errno.errno libc.errno.ERANGE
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
  if (!bits("1.7976931348623157e308", 0x7FEFFFFFFFFFFFFFULL, 0)) return 1; /* DBL_MAX */
  if (!bits("1.7976931348623159e308", 0x7FF0000000000000ULL, 1)) return 2; /* -> inf */
  if (!bits("1e309", 0x7FF0000000000000ULL, 1)) return 3;
  s = "inf";
  if (!(strtod(s, &e) > 1.7976931348623157e308) || e != s + 3) return 4;
  s = "-inf";
  if (!(strtod(s, &e) < -1.7976931348623157e308) || e != s + 4) return 5;
  s = "infinity";
  if (!(strtod(s, &e) > 1.7976931348623157e308) || e != s + 8) return 6;
  s = "INF";
  if (!(strtod(s, &e) > 1.7976931348623157e308) || e != s + 3) return 7;
  s = "Infinite";
  if (!(strtod(s, &e) > 1.7976931348623157e308) || e != s + 3) return 8;
  return 0;
}

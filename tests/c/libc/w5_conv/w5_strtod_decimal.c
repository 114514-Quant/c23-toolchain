// FEATURES: libc.stdlib.strtod
// EXIT: 0
// C23 7.24.1.8: decimal subject sequences, correctly rounded (IEEE 754
// round-to-nearest-even), ERANGE on inexact underflow.
#include <errno.h>
#include <float.h>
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
  double d;
  s = "1.5";
  if (strtod(s, &e) != 1.5 || e != s + 3) return 1;
  if (strtod("  -2.5e2", 0) != -250.0) return 2;
  if (!bits(strtod("0.1", 0), 0x3FB999999999999AULL)) return 3;
  if (!bits(strtod("1e23", 0), 0x44B52D02C7E14AF6ULL)) return 4;
  if (!bits(strtod("2.5", 0), 0x4004000000000000ULL)) return 5;
  if (!bits(strtod("1e1", 0), 0x4024000000000000ULL)) return 6; /* 10.0, exact */
  /* smallest subnormal: 5e-324 rounds to 2^-1074, inexact -> ERANGE */
  errno = 0;
  s = "5e-324";
  if (!bits(strtod(s, &e), 1ULL) || errno != ERANGE || e != s + 6) return 7;
  /* DBL_MIN: exact hex form, no ERANGE */
  errno = 0;
  if (!bits(strtod("0x1p-1022", 0), 0x0010000000000000ULL) || errno != 0) return 8;
  /* subnormal decimal: nonzero, below DBL_MIN, ERANGE */
  errno = 0;
  d = strtod("1e-320", &e);
  if (!(d > 0.0) || d >= DBL_MIN || errno != ERANGE) return 9;
  /* DBL_MAX: exact */
  errno = 0;
  if (!bits(strtod("1.7976931348623157e308", 0), 0x7FEFFFFFFFFFFFFFULL) || errno != 0)
    return 10;
  /* overflow to inf */
  errno = 0;
  if (!isinf(strtod("1.8e308", &e)) || errno != ERANGE) return 11;
  return 0;
}

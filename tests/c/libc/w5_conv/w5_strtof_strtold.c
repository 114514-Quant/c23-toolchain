// FEATURES: libc.stdlib.strtof libc.stdlib.strtold
// EXIT: 0
/* C23 7.24.1.8: strtof/strtold boundary values for float and x87 80-bit
 * long double. */
#include <float.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int bitsf(float f, uint32_t want) {
  uint32_t u;
  memcpy(&u, &f, 4);
  return u == want;
}
int main(void) {
  if (strtof("1.5", 0) != 1.5f) return 1;
  /* smallest float subnormal, exact */
  errno = 0;
  if (!bitsf(strtof("0x1p-149", 0), 1u) || errno != 0) return 2;
  /* 1e-45 rounds up to the smallest subnormal, inexact -> ERANGE */
  errno = 0;
  if (!bitsf(strtof("1e-45", 0), 1u) || errno != ERANGE) return 3;
  /* float overflow */
  errno = 0;
  if (!isinf(strtof("0x1p128", 0)) || errno != ERANGE) return 4;
  /* long double: LDBL_MIN exact */
  errno = 0;
  if (strtold("0x1p-16382", 0) != LDBL_MIN || errno != 0) return 5;
  /* smallest long double subnormal 2^-16445, exact */
  errno = 0;
  {
    long double ld = strtold("0x1p-16445", 0);
    if (!(ld > 0.0L) || ld >= LDBL_MIN || errno != 0) return 6;
  }
  /* long double overflow */
  errno = 0;
  if (!isinf(strtold("0x1p16384", 0)) || errno != ERANGE) return 7;
  /* LDBL_MAX from decimal */
  errno = 0;
  if (strtold("1.18973149535723176502e4932", 0) != LDBL_MAX || errno != 0) return 8;
  return 0;
}

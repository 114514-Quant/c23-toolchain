// FEATURES: libc.stdlib.strtol
// EXIT: 0
/* C23 7.24.1.7: strtol edge cases - ERANGE, endptr on no-conversion,
 * base 1 rejection, base 36. */
#include <errno.h>
#include <stdlib.h>
int main(void) {
  char *e;
  errno = 0;
  if (strtol("9223372036854775808", &e, 10) != 0x7fffffffffffffffL) return 1;
  if (errno != ERANGE) return 2;
  errno = 0;
  if (strtol("-9223372036854775809", &e, 10) != 0x8000000000000000L) return 3;
  if (errno != ERANGE) return 4;
  errno = 0;
  if (strtol("0x1p3", &e, 16) != 1 || e == 0 || *e != 'p') return 5;
  if (errno != 0) return 6;
  errno = 0;
  if (strtol("zzz", &e, 36) != 35L * 36 * 36 + 35 * 36 + 35) return 7;
  if (errno != 0) return 8;
  errno = 0;
  if (strtol("0b101", &e, 1) != 0) return 9; /* base 1 invalid */
  if (errno != EINVAL) return 10;
  errno = 0;
  if (strtol("0", &e, 0) != 0 || e == 0 || *e != '\0') return 11;
  if (errno != 0) return 12;
  errno = 0;
  if (strtol("0777", &e, 0) != 511 || e == 0 || *e != '\0') return 13;
  return 0;
}

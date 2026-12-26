// FEATURES: libc.stdlib.strtol libc.stdlib.strtoll libc.stdlib.strtoul libc.stdlib.strtoull
// EXIT: 0
// C23 7.24.1.7p9: on overflow the result is clamped to the type extreme and
// errno is set to ERANGE.  errno is never cleared on a successful conversion.
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  /* in range: errno untouched (still 0 from the reset below) */
  errno = 0;
  s = "9223372036854775807";
  if (strtol(s, &e, 10) != LONG_MAX || e != s + 19 || errno != 0) return 1;
  errno = 0;
  s = "-9223372036854775808";
  if (strtol(s, &e, 10) != LONG_MIN || errno != 0) return 2;
  /* overflow: long is 64-bit here, so 2^63 is out of range */
  errno = 0;
  s = "9223372036854775808";
  if (strtol(s, &e, 10) != LONG_MAX || errno != ERANGE) return 3;
  errno = 0;
  s = "-9223372036854775809";
  if (strtol(s, &e, 10) != LONG_MIN || errno != ERANGE) return 4;
  /* strtoll boundaries */
  errno = 0;
  s = "9223372036854775807";
  if (strtoll(s, &e, 10) != LLONG_MAX || errno != 0) return 5;
  errno = 0;
  s = "9223372036854775808";
  if (strtoll(s, &e, 10) != LLONG_MAX || errno != ERANGE) return 6;
  errno = 0;
  s = "-9223372036854775809";
  if (strtoll(s, &e, 10) != LLONG_MIN || errno != ERANGE) return 7;
  /* unsigned overflow */
  errno = 0;
  s = "18446744073709551615";
  if (strtoul(s, &e, 10) != ULONG_MAX || errno != 0) return 8;
  errno = 0;
  s = "18446744073709551616";
  if (strtoul(s, &e, 10) != ULONG_MAX || errno != ERANGE) return 9;
  errno = 0;
  s = "18446744073709551616";
  if (strtoull(s, &e, 10) != ULLONG_MAX || errno != ERANGE) return 10;
  /* hex overflow */
  errno = 0;
  s = "0x10000000000000000"; /* 2^64 */
  if (strtoul(s, &e, 16) != ULONG_MAX || errno != ERANGE) return 11;
  return 0;
}

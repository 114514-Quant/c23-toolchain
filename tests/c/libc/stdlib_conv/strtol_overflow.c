// FEATURES: libc.stdlib.strtol libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "9223372036854775808";
  errno = 0;
  if (strtol(s, &e, 10) != LONG_MAX || errno != ERANGE || e != s + 19) return 1;
  s = "-9223372036854775809";
  errno = 0;
  if (strtol(s, &e, 10) != LONG_MIN || errno != ERANGE || e != s + 20) return 2;
  s = "99999999999999999999999";
  errno = 0;
  if (strtol(s, &e, 10) != LONG_MAX || errno != ERANGE || e != s + 23) return 3;
  s = "0x8000000000000000";
  errno = 0;
  if (strtol(s, &e, 16) != LONG_MAX || errno != ERANGE || e != s + 18) return 4;
  return 0;
}

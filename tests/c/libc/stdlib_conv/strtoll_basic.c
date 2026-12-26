// FEATURES: libc.stdlib.strtoll libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "42"; if (strtoll(s, &e, 10) != 42LL || e != s + 2) return 1;
  s = "9223372036854775807";
  errno = 0;
  if (strtoll(s, &e, 10) != LLONG_MAX || errno != 0 || e != s + 19) return 2;
  s = "-9223372036854775808";
  errno = 0;
  if (strtoll(s, &e, 10) != LLONG_MIN || errno != 0 || e != s + 20) return 3;
  s = "9223372036854775808";
  errno = 0;
  if (strtoll(s, &e, 10) != LLONG_MAX || errno != ERANGE || e != s + 19) return 4;
  s = "-9223372036854775809";
  errno = 0;
  if (strtoll(s, &e, 10) != LLONG_MIN || errno != ERANGE || e != s + 20) return 5;
  return 0;
}

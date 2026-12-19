// FEATURES: libc.stdlib.strtol libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "9223372036854775807";
  errno = 0;
  if (strtol(s, &e, 10) != LONG_MAX || errno != 0 || e != s + 19) return 1;
  s = " -9223372036854775808";
  errno = 0;
  if (strtol(s, &e, 0) != LONG_MIN || errno != 0 || e != s + 21) return 2;
  s = "0x7fffffffffffffff";
  errno = 0;
  if (strtol(s, &e, 16) != LONG_MAX || errno != 0 || e != s + 18) return 3;
  return 0;
}

// FEATURES: libc.stdlib.strtoull libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "42"; if (strtoull(s, &e, 10) != 42ULL || e != s + 2) return 1;
  s = "18446744073709551615";
  errno = 0;
  if (strtoull(s, &e, 10) != ULLONG_MAX || errno != 0 || e != s + 20) return 2;
  s = "-2";
  errno = 0;
  if (strtoull(s, &e, 10) != ULLONG_MAX - 1 || errno != 0 || e != s + 2) return 3;
  s = "18446744073709551616";
  errno = 0;
  if (strtoull(s, &e, 10) != ULLONG_MAX || errno != ERANGE || e != s + 20) return 4;
  s = "3w5e11264sgsf";
  errno = 0;
  if (strtoull(s, &e, 36) != ULLONG_MAX || errno != 0 || e != s + 13) return 5;
  return 0;
}

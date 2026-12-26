// FEATURES: libc.stdlib.strtoul libc.errno.errno libc.errno.ERANGE
// EXIT: 0
#include <stdlib.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "42"; if (strtoul(s, &e, 10) != 42UL || e != s + 2) return 1;
  s = "-1";
  errno = 0;
  if (strtoul(s, &e, 10) != ULONG_MAX || errno != 0 || e != s + 2) return 2;
  s = "-9223372036854775809";
  errno = 0;
  if (strtoul(s, &e, 10) != 9223372036854775807UL || errno != 0 || e != s + 20) return 3;
  s = "18446744073709551615";
  errno = 0;
  if (strtoul(s, &e, 10) != ULONG_MAX || errno != 0 || e != s + 20) return 4;
  s = "18446744073709551616";
  errno = 0;
  if (strtoul(s, &e, 10) != ULONG_MAX || errno != ERANGE || e != s + 20) return 5;
  s = "0xffffffffffffffff";
  errno = 0;
  if (strtoul(s, &e, 16) != ULONG_MAX || errno != 0 || e != s + 18) return 6;
  s = "0x10000000000000000";
  errno = 0;
  if (strtoul(s, &e, 16) != ULONG_MAX || errno != ERANGE || e != s + 19) return 7;
  s = "fffffffffffffffff";
  errno = 0;
  if (strtoul(s, &e, 16) != ULONG_MAX || errno != ERANGE || e != s + 17) return 8;
  return 0;
}

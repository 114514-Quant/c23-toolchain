// FEATURES: libc.stdlib.strtoull libc.stdlib.strtoll
// EXIT: 0
/* C23 7.24.1.7: strtoll/strtoull with hex and C23 binary prefixes. */
#include <errno.h>
#include <stdlib.h>
int main(void) {
  char *e;
  errno = 0;
  if (strtoll("0x7fffffffffffffff", &e, 0) != 0x7fffffffffffffffLL) return 1;
  if (e == 0 || *e != '\0') return 2;
  errno = 0;
  if (strtoll("-0x8000000000000000", 0, 0) != -0x8000000000000000LL) return 3;
  errno = 0;
  if (strtoull("0xffffffffffffffff", &e, 0) != 0xffffffffffffffffULL) return 4;
  if (errno != 0) return 5;
  errno = 0;
  if (strtoull("0b1111", &e, 2) != 15ULL) return 6;
  if (e == 0 || *e != '\0') return 7;
  errno = 0;
  if (strtoull("0b1111", &e, 0) != 15ULL) return 8;
  if (errno != 0) return 9;
  /* overflow */
  errno = 0;
  if (strtoll("0x8000000000000000", &e, 0) != 0x7fffffffffffffffLL) return 10;
  if (errno != ERANGE) return 11;
  errno = 0;
  if (strtoull("-1", &e, 0) != 0xffffffffffffffffULL) return 12;
  if (errno != 0) return 13;
  return 0;
}

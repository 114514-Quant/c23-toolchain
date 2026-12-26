// FEATURES: libc.stdlib.strtol
// EXIT: 0
/* C23 7.24.1.7: strtol base 16 with 0x prefix, and base 16 without. */
#include <errno.h>
#include <stdlib.h>
int main(void) {
  char *e;
  errno = 0;
  if (strtol("0x1f", &e, 16) != 31 || e == 0 || *e != '\0') return 1;
  if (errno != 0) return 2;
  errno = 0;
  if (strtol("1f", &e, 16) != 31 || e == 0 || *e != '\0') return 3;
  errno = 0;
  if (strtol("0X1F", &e, 16) != 31 || e == 0 || *e != '\0') return 4;
  errno = 0;
  if (strtol("0x", &e, 16) != 0 || e == 0 || *e != 'x') return 5;
  if (errno != 0) return 6;
  errno = 0;
  if (strtol("0xg", &e, 16) != 0 || e == 0 || *e != 'x') return 7;
  errno = 0;
  if (strtol("-0x10", &e, 16) != -16 || e == 0 || *e != '\0') return 8;
  errno = 0;
  if (strtol("  0x10", &e, 16) != 16 || e == 0 || *e != '\0') return 9;
  return 0;
}

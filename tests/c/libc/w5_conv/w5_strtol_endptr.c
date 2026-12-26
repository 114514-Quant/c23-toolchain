// FEATURES: libc.stdlib.strtol
// EXIT: 0
// C23 7.24.1.7: *endptr points past the last digit consumed, or to nptr when
// no conversion was performed.  endptr may be NULL.
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "123abc"; if (strtol(s, &e, 10) != 123L || e != s + 3) return 1;
  s = "abc"; if (strtol(s, &e, 10) != 0L || e != s) return 2;
  s = "0x1g"; if (strtol(s, &e, 16) != 1L || e != s + 3) return 3;
  s = "0x1g"; if (strtol(s, &e, 0) != 1L || e != s + 3) return 4;
  s = "0777"; if (strtol(s, &e, 0) != 511L || e != s + 4) return 5;
  s = "0778"; if (strtol(s, &e, 0) != 63L || e != s + 3) return 6;
  s = ""; if (strtol(s, &e, 10) != 0L || e != s) return 7;
  s = "+"; if (strtol(s, &e, 10) != 0L || e != s) return 8;
  s = "-"; if (strtol(s, &e, 10) != 0L || e != s) return 9;
  s = "  -56q"; if (strtol(s, &e, 10) != -56L || e != s + 5) return 10;
  s = "0x"; if (strtol(s, &e, 16) != 0L || e != s + 1) return 11;
  s = " +0x10"; if (strtol(s, &e, 0) != 16L || e != s + 6) return 12;
  s = "  \t\n+42"; if (strtol(s, &e, 10) != 42L || e != s + 7) return 13;
  if (strtol("42", (char **)0, 10) != 42L) return 14;
  return 0;
}

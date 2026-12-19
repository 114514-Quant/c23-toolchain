// FEATURES: libc.stdlib.strtol
// EXIT: 0
// C23 7.24.1.7: base 2 accepts an optional 0b/0B prefix; base 0 detects a
// binary integer constant (6.4.4.1).  The prefix is only consumed when a
// binary digit follows, otherwise just the leading "0" is the subject.
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "0b1010"; if (strtol(s, &e, 2) != 10L || e != s + 6) return 1;
  s = "0B1010"; if (strtol(s, &e, 2) != 10L || e != s + 6) return 2;
  s = "0b1010"; if (strtol(s, &e, 0) != 10L || e != s + 6) return 3;
  s = "-0b1010"; if (strtol(s, &e, 2) != -10L || e != s + 7) return 4;
  s = "0b1"; if (strtol(s, &e, 2) != 1L || e != s + 3) return 5;
  s = "0b"; if (strtol(s, &e, 2) != 0L || e != s + 1) return 6;
  s = "0b2"; if (strtol(s, &e, 2) != 0L || e != s + 1) return 7;
  s = "0b"; if (strtol(s, &e, 0) != 0L || e != s + 1) return 8;
  s = "0b1010"; if (strtol(s, &e, 16) != 0x0b1010L || e != s + 6) return 9; /* 'b' is a hex digit */
  s = "0b1010"; if (strtol(s, &e, 8) != 0L || e != s + 1) return 10;
  s = "0b1010"; if (strtol(s, &e, 36) != 18522468L || e != s + 6) return 11;
  s = "0B1"; if (strtol(s, &e, 0) != 1L || e != s + 3) return 12;
  return 0;
}

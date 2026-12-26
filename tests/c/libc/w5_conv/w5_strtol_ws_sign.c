// FEATURES: libc.stdlib.strtol
// EXIT: 0
// C23 7.24.1.7: optional whitespace (as by isspace) and an optional +/-
// sign; the sign must be adjacent to the digits.
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "\f\n\r\t\v 55"; if (strtol(s, &e, 10) != 55L || e != s + 8) return 1;
  s = "- 5"; if (strtol(s, &e, 10) != 0L || e != s) return 2;
  s = "+ 5"; if (strtol(s, &e, 10) != 0L || e != s) return 3;
  s = "--5"; if (strtol(s, &e, 10) != 0L || e != s) return 4;
  s = "+-5"; if (strtol(s, &e, 10) != 0L || e != s) return 5;
  s = " -5"; if (strtol(s, &e, 10) != -5L || e != s + 3) return 6;
  s = "+5"; if (strtol(s, &e, 10) != 5L || e != s + 2) return 7;
  s = "\t-0"; if (strtol(s, &e, 10) != 0L || e != s + 3) return 8;
  s = " \n\t\r\v\f+1"; if (strtol(s, &e, 10) != 1L || e != s + 8) return 9;
  return 0;
}

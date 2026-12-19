// FEATURES: libc.stdlib.strtol
// C23 7.24.1.7: bases 2..36; a-z and A-Z are digits with values 10..35.
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "zz"; if (strtol(s, &e, 36) != 1295L || e != s + 2) return 1;
  s = "Zz"; if (strtol(s, &e, 36) != 1295L || e != s + 2) return 2;
  s = "hello"; if (strtol(s, &e, 36) != 29234652L || e != s + 5) return 3;
  s = "101"; if (strtol(s, &e, 3) != 10L || e != s + 3) return 4;
  s = "777"; if (strtol(s, &e, 8) != 511L || e != s + 3) return 5;
  s = "cafe"; if (strtol(s, &e, 16) != 0xcafeL || e != s + 4) return 6;
  s = "123"; if (strtol(s, &e, 9) != 102L || e != s + 3) return 7;
  s = "g"; if (strtol(s, &e, 17) != 16L || e != s + 1) return 8;
  s = "h"; if (strtol(s, &e, 18) != 17L || e != s + 1) return 9;
  s = "10"; if (strtol(s, &e, 2) != 2L || e != s + 2) return 10;
  s = "10"; if (strtol(s, &e, 36) != 36L || e != s + 2) return 11;
  s = "4321"; if (strtol(s, &e, 5) != 586L || e != s + 4) return 12;
  s = "zzzzzz"; if (strtol(s, &e, 36) != 2176782335L || e != s + 6) return 13;
  return 0;
}

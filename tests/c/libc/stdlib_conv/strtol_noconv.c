// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = ""; if (strtol(s, &e, 10) != 0L || e != s) return 1;
  s = "abc"; if (strtol(s, &e, 10) != 0L || e != s) return 2;
  s = "+"; if (strtol(s, &e, 10) != 0L || e != s) return 3;
  s = "-"; if (strtol(s, &e, 10) != 0L || e != s) return 4;
  s = " + 12"; if (strtol(s, &e, 10) != 0L || e != s) return 5;
  s = "2"; if (strtol(s, &e, 2) != 0L || e != s) return 6;
  s = "e5"; if (strtol(s, &e, 10) != 0L || e != s) return 7;
  return 0;
}

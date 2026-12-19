// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "1010"; if (strtol(s, &e, 2) != 10L || e != s + 4) return 1;
  s = "777"; if (strtol(s, &e, 8) != 511L || e != s + 3) return 2;
  s = "ff"; if (strtol(s, &e, 16) != 255L || e != s + 2) return 3;
  s = "zZ"; if (strtol(s, &e, 36) != 1295L || e != s + 2) return 4;
  s = "36"; if (strtol(s, &e, 36) != 114L || e != s + 2) return 5;
  s = "4321"; if (strtol(s, &e, 5) != 586L || e != s + 4) return 6;
  s = "10"; if (strtol(s, &e, 2) != 2L || e != s + 2) return 7;
  s = "10"; if (strtol(s, &e, 36) != 36L || e != s + 2) return 8;
  return 0;
}

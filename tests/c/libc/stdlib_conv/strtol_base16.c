// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "0x10"; if (strtol(s, &e, 16) != 16L || e != s + 4) return 1;
  s = "0X10"; if (strtol(s, &e, 16) != 16L || e != s + 4) return 2;
  s = "ff"; if (strtol(s, &e, 16) != 255L || e != s + 2) return 3;
  s = "0x"; if (strtol(s, &e, 16) != 0L || e != s + 1) return 4;
  s = " -0x1a"; if (strtol(s, &e, 0) != -26L || e != s + 6) return 5;
  s = "+0x1A"; if (strtol(s, &e, 16) != 26L || e != s + 5) return 6;
  s = "-ff"; if (strtol(s, &e, 16) != -255L || e != s + 3) return 7;
  s = "-010"; if (strtol(s, &e, 0) != -8L || e != s + 4) return 8;
  return 0;
}

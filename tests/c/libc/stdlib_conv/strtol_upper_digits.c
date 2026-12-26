// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "0XFF"; if (strtol(s, &e, 16) != 255L || e != s + 4) return 1;
  s = "0Xff"; if (strtol(s, &e, 0) != 255L || e != s + 4) return 2;
  s = "Zz"; if (strtol(s, &e, 36) != 1295L || e != s + 2) return 3;
  s = "7f"; if (strtol(s, &e, 16) != 127L || e != s + 2) return 4;
  s = "0x7F"; if (strtol(s, &e, 16) != 127L || e != s + 4) return 5;
  return 0;
}

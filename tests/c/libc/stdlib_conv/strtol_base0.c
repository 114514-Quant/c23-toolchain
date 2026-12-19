// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "0x1f"; if (strtol(s, &e, 0) != 31L || e != s + 4) return 1;
  s = "0X1A"; if (strtol(s, &e, 0) != 26L || e != s + 4) return 2;
  s = "010"; if (strtol(s, &e, 0) != 8L || e != s + 3) return 3;
  s = "10"; if (strtol(s, &e, 0) != 10L || e != s + 2) return 4;
  s = "0"; if (strtol(s, &e, 0) != 0L || e != s + 1) return 5;
  s = "0x"; if (strtol(s, &e, 0) != 0L || e != s + 1) return 6;
  s = "0X0"; if (strtol(s, &e, 0) != 0L || e != s + 3) return 7;
  s = "0000000000000000000000042"; if (strtol(s, &e, 0) != 34L || e != s + 25) return 8;
  return 0;
}

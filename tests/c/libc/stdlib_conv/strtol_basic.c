// FEATURES: libc.stdlib.strtol
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = "42"; if (strtol(s, &e, 10) != 42L || e != s + 2) return 1;
  s = "12abc"; if (strtol(s, &e, 10) != 12L || e != s + 2) return 2;
  s = "  \t\n+42"; if (strtol(s, &e, 10) != 42L || e != s + 7) return 3;
  s = "0"; if (strtol(s, &e, 10) != 0L || e != s + 1) return 4;
  s = "-7"; if (strtol(s, &e, 10) != -7L || e != s + 2) return 5;
  s = "+7"; if (strtol(s, &e, 10) != 7L || e != s + 2) return 6;
  s = " \v\f\r42"; if (strtol(s, &e, 10) != 42L || e != s + 6) return 7;
  return 0;
}

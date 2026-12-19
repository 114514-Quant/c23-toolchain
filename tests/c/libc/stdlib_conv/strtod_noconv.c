// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  const char *s;
  char *e;
  s = ""; if (strtod(s, &e) != 0.0 || e != s) return 1;
  s = "e5"; if (strtod(s, &e) != 0.0 || e != s) return 2;
  s = "."; if (strtod(s, &e) != 0.0 || e != s) return 3;
  s = "-."; if (strtod(s, &e) != 0.0 || e != s) return 4;
  s = "abc"; if (strtod(s, &e) != 0.0 || e != s) return 5;
  s = "1e"; if (strtod(s, &e) != 1.0 || e != s + 1) return 6;
  s = "1e+"; if (strtod(s, &e) != 1.0 || e != s + 1) return 7;
  s = "1e-"; if (strtod(s, &e) != 1.0 || e != s + 1) return 8;
  return 0;
}

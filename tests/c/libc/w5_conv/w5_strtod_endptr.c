// FEATURES: libc.stdlib.strtod
// EXIT: 0
#include <stddef.h>
#include <stdlib.h>
int main(void) {
  const char *s;
  char *e;
  s = "3.14xyz";
  if (strtod(s, &e) != 3.14 || e != s + 4) return 1;
  s = "xyz";
  if (strtod(s, &e) != 0.0 || e != s) return 2;
  s = "";
  if (strtod(s, &e) != 0.0 || e != s) return 3;
  s = "  42.5";
  if (strtod(s, &e) != 42.5 || e != s + 6) return 4;
  s = ".5";
  if (strtod(s, &e) != 0.5 || e != s + 2) return 5;
  s = "5.";
  if (strtod(s, &e) != 5.0 || e != s + 2) return 6;
  s = "+.5e1";
  if (strtod(s, &e) != 5.0 || e != s + 5) return 7;
  s = "1e";
  if (strtod(s, &e) != 1.0 || e != s + 1) return 8;
  s = "1e+";
  if (strtod(s, &e) != 1.0 || e != s + 1) return 9;
  s = "0x.8p2";
  if (strtod(s, &e) != 2.0 || e != s + 6) return 10;
  return 0;
}

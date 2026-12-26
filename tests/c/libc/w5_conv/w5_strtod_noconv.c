// FEATURES: libc.stdlib.strtod
// EXIT: 0
/* C23 7.24.1.8: strtod no-conversion and endptr semantics. */
#include <stdlib.h>
int main(void) {
  char *e;
  if (strtod("  .5", &e) != 0.5 || *e) return 1; /* bare '.' digits */
  if (strtod("  +.5", &e) != 0.5 || *e) return 2;
  if (strtod("5.", &e) != 5.0 || *e) return 3; /* trailing '.' */
  if (strtod("0x", &e) != 0.0 || *e != 'x') return 4; /* only "0" consumed */
  if (e != 0 && *e != 'x') return 5;
  if (strtod("0xg", &e) != 0.0) return 6;
  if (e != 0 && *e != 'x') return 7;
  if (strtod("e5", &e) != 0.0 || e == 0 || *e != 'e') return 8;
  if (strtod("p5", &e) != 0.0 || e == 0 || *e != 'p') return 9;
  if (strtod("", &e) != 0.0 || e == 0 || *e != '\0') return 10;
  if (strtod("  ", &e) != 0.0 || e == 0 || *e != ' ') return 11;
  if (strtod("i", &e) != 0.0 || e == 0 || *e != 'i') return 12;
  if (strtod("n", &e) != 0.0 || e == 0 || *e != 'n') return 13;
  return 0;
}

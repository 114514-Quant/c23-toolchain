// EXIT: 0
// FEATURES: libc.math.frexp libc.math.frexpf libc.math.frexpl libc.math.ldexp libc.math.ldexpf libc.math.ldexpl
#include <math.h>
int main(void) {
  int e;
  if (frexp(12.0, &e) != 0.75 || e != 4) return 1;
  if (frexp(-12.0, &e) != -0.75 || e != 4) return 2;
  if (frexp(0.0, &e) != 0.0 || e != 0) return 3;
  if (frexp(6.0, &e) != 0.75 || e != 3) return 4;
  if (frexpf(6.0f, &e) != 0.75f || e != 3) return 5;
  if (frexpl(12.0L, &e) != 0.75L || e != 4) return 6;
  if (ldexp(0.75, 4) != 12.0) return 7;
  if (ldexp(1.0, -1) != 0.5) return 8;
  if (ldexp(0.0, 100) != 0.0) return 9;
  if (ldexpf(1.5f, 2) != 6.0f) return 10;
  if (ldexpl(0.75L, 4) != 12.0L) return 11;
  if (ldexp(1.0, 0) != 1.0) return 12;
  return 0;
}

// FEATURES: lang.std.knr-def lang.type.promotion
// K&R definition with a `float` parameter: the parameter is subject to
// default argument promotions (C23 6.9.1p10), so the incoming argument
// arrives in a double slot and the local must read it as (double) float.
// GCC/clang: g(1.5) == 1.5.  c23cc currently returns 0.0 (reads the double
// slot through a float-typed local without conversion).
// CFLAGS: -std=gnu11
// MODE: run
#include <stdio.h>
double g(x) float x; { return x; }
int main(void) {
  printf("%d\n", g(1.5) == 1.5f);
  return 0;
}

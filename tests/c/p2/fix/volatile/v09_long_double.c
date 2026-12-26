// v09: volatile long double: the x87 80-bit type has no atomic form, so the
// access keeps the plain load/store; the value semantics must still be exact
// and the two reads must return the same bits (printed via int casts, the
// oracle printf subset only takes integer conversions).
// FEATURES: lang.type.long-double lang.type.qualifiers lang.expr.cast libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile long double ld = 1.5L;
int main(void) {
  ld = ld * 2;
  long double a = ld;
  long double b = ld;
  printf("%d %d\n", (int)a, (int)b);
  return 0;
}

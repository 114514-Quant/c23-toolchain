// FEATURES: lang.expr.relational lang.expr.equality
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* 64-bit comparisons */
  long a = 9223372036854775807L;   /* LONG_MAX */
  long b = -9223372036854775807L - 1;  /* LONG_MIN, no literal overflow */
  printf("%d\n", a > b);
  printf("%d\n", b < a);
  printf("%d\n", a == 9223372036854775807L);
  printf("%d\n", b != a);
  /* unsigned long comparisons */
  unsigned long u = 18446744073709551615UL;   /* ULONG_MAX */
  printf("%d\n", u > 0);
  printf("%d\n", u > a);           /* 1: a converts to unsigned long */
  /* mixed 32/64 */
  int i = -5;
  printf("%d\n", i < 0L);
  printf("%d\n", (long)i < 0UL);   /* 0: (long)-5 converts to huge unsigned */
  /* equality of computed values */
  long c = 3000000000L - 1000000000L;
  printf("%d\n", c == 2000000000L);
  return 0;
}

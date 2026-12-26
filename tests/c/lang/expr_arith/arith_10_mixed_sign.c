// FEATURES: lang.expr.arith lang.type.uac
// ORACLE: usual arithmetic conversions (int/unsigned, long/unsigned long)
#include <stdio.h>
int main(void) {
  int i = -2;
  unsigned u = 4u;
  long l = -2L;
  unsigned long ul = 4UL;
  printf("%u\n", (unsigned)(i + u));
  printf("%d\n", i < (int)u);
  printf("%d\n", i < u);
  printf("%ld\n", l + (long)u);
  printf("%d\n", l < (long)ul);
  printf("%d\n", l < ul);
  printf("%lu\n", (unsigned long)(l + ul));
  return 0;
}

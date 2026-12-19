// FEATURES: lang.expr.incdec lang.type.uac
// ORACLE: any
#include <stdio.h>
int main(void) {
  long l = 9000000000L;
  l++;
  printf("%ld\n", l);
  unsigned short us = 65535;
  us++;
  printf("%d\n", us);        /* 0 */
  unsigned long ul = 0;
  ul--;
  printf("%lu\n", ul);       /* ULONG_MAX */
  double d = 1.5;
  d++;
  printf("%d\n", (int)d);    /* 2 */
  float f = 0.5f;
  --f;
  printf("%d\n", (int)f);    /* 0 */
  return 0;
}

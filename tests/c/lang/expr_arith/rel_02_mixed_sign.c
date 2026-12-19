// FEATURES: lang.expr.relational lang.type.uac
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* usual arithmetic conversions: -1 becomes 4294967295u */
  int i = -1;
  unsigned u = 1u;
  printf("%d\n", i < u);   /* 0 */
  printf("%d\n", i > u);   /* 1 */
  long l = -1;
  printf("%d\n", l < u);   /* 1: unsigned promotes to long */
  unsigned long ul = 1;
  printf("%d\n", l < ul);  /* 0 */
  short s = -3;
  printf("%d\n", s < 0);   /* 1: short promotes to int */
  unsigned char uc = 200;
  printf("%d\n", uc > 0);  /* 1 */
  printf("%d\n", uc > 100);
  long big = 4000000000L;
  printf("%d\n", big > 0);
  printf("%d\n", big < 5000000000L);
  return 0;
}

// FEATURES: lang.expr.assign
// ORACLE: any
/* assignment converts the right operand to the type of the left (6.5.16.1) */
#include <stdio.h>
int main(void) {
  int i;
  unsigned u;
  unsigned char c;
  c = 300;
  printf("%u\n", c);
  i = -1;
  u = i;
  printf("%u\n", u);
  i = 4294967295u;
  printf("%d\n", i);
  return 0;
}

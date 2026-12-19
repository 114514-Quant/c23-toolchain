// FEATURES: lang.expr.compound-assign
// MODE: run
// ORACLE: any
// 6.5.16.2: compound assignment converts back to the left type
#include <stdio.h>
int main(void) {
  char c = 100;
  c += 100;
  printf("%d\n", c);
  unsigned char uc = 200;
  uc += 100;
  printf("%d\n", uc);
  return 0;
}

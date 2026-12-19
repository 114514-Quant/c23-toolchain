// FEATURES: lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%x\n", 0xFFu ^ 0x0Fu);
  printf("%x\n", 0xFFu ^ 0xFFu);
  printf("%d\n", 5 ^ 3);
  printf("%d\n", 5 ^ 5);
  printf("%d\n", 5 ^ 0);
  return 0;
}

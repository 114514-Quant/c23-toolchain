// FEATURES: lang.expr.bitwise
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%x\n", 0xF0u | 0x0Fu);
  printf("%d\n", 12 | 10);
  printf("%d\n", 0 | 0);
  printf("%d\n", 5 | 3);
  return 0;
}

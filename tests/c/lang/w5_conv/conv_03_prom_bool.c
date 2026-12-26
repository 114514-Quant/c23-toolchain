// FEATURES: lang.type.promotion lang.type.bool
// MODE: run
// ORACLE: any
// 6.3.1.1: _Bool promotes to int
#include <stdio.h>
int main(void) {
  _Bool b = 1;
  _Bool z = 0;
  printf("%zu\n", sizeof(b + 0));
  printf("%d\n", b + b);
  printf("%d\n", -b);
  printf("%d\n", z + z);
  printf("%d\n", b + b + b);
  return 0;
}

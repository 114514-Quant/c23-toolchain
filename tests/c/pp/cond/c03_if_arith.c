// FEATURES: pp.if pp.if-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 2 + 2 == 4 && 10 - 3 == 7 && 3 * 4 == 12
  printf("ok\n");
#endif
  return 0;
}

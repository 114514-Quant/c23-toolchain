// FEATURES: pp.if-arith
#include <stdio.h>
int main(void) {
#if 7 / 2 == 3 && 7 % 2 == 1 && -7 / 2 == -3 && -7 % 2 == -1
  printf("dm\n");
#endif
  return 0;
}

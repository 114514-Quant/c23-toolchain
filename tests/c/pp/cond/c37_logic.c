// FEATURES: pp.if-arith
#include <stdio.h>
int main(void) {
#if (1 && 1) && !(0) && (1 || 0) && (0 || 1)
  printf("l1\n");
#endif
#if 2 > 1 ? 10 : 20
  printf("l2\n");
#endif
#if (1 ? 2 : 3) == 2
  printf("l3\n");
#endif
  return 0;
}

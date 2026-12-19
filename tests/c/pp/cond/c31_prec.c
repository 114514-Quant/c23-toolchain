// FEATURES: pp.if-arith
#include <stdio.h>
int main(void) {
#if 1 + 2 * 3 == 7 && (1 + 2) * 3 == 9
  printf("p1\n");
#endif
#if 1 << 10 == 1024
  printf("p2\n");
#endif
  return 0;
}

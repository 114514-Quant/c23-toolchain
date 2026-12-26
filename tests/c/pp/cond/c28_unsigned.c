// FEATURES: pp.if-unsigned
#include <stdio.h>
int main(void) {
#if -1 > 0u
  printf("u1\n");
#endif
#if 100 - 200u > 0
  printf("u2\n");
#endif
#if -1 < 0
  printf("s1\n");
#endif
  return 0;
}

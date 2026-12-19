// FEATURES: pp.if-unsigned
#include <stdio.h>
int main(void) {
#if 0u - 1 > 0
  printf("wrap\n");
#endif
#if -1 == 0xFFFFFFFFFFFFFFFF
  printf("max\n");
#endif
  return 0;
}

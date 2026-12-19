// FEATURES: pp.if pp.nesting
#include <stdio.h>
int main(void) {
#if 1
  printf("outer-");
#if 0
  printf("inner-bad");
#else
  printf("inner-good");
#endif
  printf("\n");
#endif
  return 0;
}

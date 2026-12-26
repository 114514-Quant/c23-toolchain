// FEATURES: pp.defined pp.if-arith
#define A 5
#include <stdio.h>
int main(void) {
#if defined A && A == 5
  printf("av\n");
#endif
#if defined B || B == 0
  printf("bz\n");
#endif
  return 0;
}

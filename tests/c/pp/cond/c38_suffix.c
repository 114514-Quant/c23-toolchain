// FEATURES: pp.if-arith
#include <stdio.h>
int main(void) {
#if 1000u == 1000 && 42l == 42 && 42ll == 42 && 42ul == 42
  printf("sfx\n");
#endif
  return 0;
}

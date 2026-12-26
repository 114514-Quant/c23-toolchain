// FEATURES: pp.elifdef
#include <stdio.h>
#define C1
int main(void) {
#ifdef A_A
  printf("a\n");
#elifdef B_B
  printf("b\n");
#elifdef C1
  printf("c\n");
#endif
  return 0;
}

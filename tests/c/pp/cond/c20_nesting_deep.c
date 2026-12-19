// FEATURES: pp.if pp.nesting
#include <stdio.h>
#define A 1
#define B 0
int main(void) {
#if A
  printf("a");
# if B
  printf("x");
# else
  printf("b");
#  if !B
  printf("c");
#  endif
# endif
  printf("\n");
#endif
  return 0;
}

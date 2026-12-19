// FEATURES: pp.elif
#include <stdio.h>
int main(void) {
#if 0
  printf("a\n");
#elif 0
  printf("b\n");
#else
  printf("else\n");
#endif
  return 0;
}

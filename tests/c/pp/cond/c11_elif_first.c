// FEATURES: pp.elif
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 1
  printf("first\n");
#elif 1
  printf("second\n");
#endif
  return 0;
}

// FEATURES: pp.if
#include <stdio.h>
int main(void) {
#if true == 1 && false == 0
  printf("tf\n");
#endif
#if true && !false
  printf("tf2\n");
#endif
  return 0;
}

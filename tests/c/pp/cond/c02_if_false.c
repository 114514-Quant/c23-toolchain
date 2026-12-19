// FEATURES: pp.if
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 0
  printf("dead\n");
#else
  printf("else\n");
#endif
  return 0;
}

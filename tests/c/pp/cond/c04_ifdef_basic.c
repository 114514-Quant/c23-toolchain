// FEATURES: pp.ifdef
// ORACLE: any
#define FEATURE_A
#include <stdio.h>
int main(void) {
#ifdef FEATURE_A
  printf("a\n");
#else
  printf("b\n");
#endif
  return 0;
}

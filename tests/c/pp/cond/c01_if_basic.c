// FEATURES: pp.if
// ORACLE: any
#include <stdio.h>
int main(void) {
#if 1
  printf("taken\n");
#else
  printf("skipped\n");
#endif
  return 0;
}

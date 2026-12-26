// FEATURES: pp.nesting
#include <stdio.h>
int main(void) {
#if 0
#if 1
  printf("no1\n");
#else
  printf("no2\n");
#endif
  printf("no3\n");
#endif
  printf("done\n");
  return 0;
}

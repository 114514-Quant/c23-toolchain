// FEATURES: pp.ifdef pp.nesting
#include <stdio.h>
#define OUTER
int main(void) {
#ifdef OUTER
#ifdef INNER_X
  printf("bad\n");
#else
  printf("outer-no-inner\n");
#endif
#endif
  return 0;
}

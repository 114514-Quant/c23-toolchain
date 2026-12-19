// FEATURES: pp.elifdef pp.nesting
#define MARKER
#include <stdio.h>
int main(void) {
#if 0
  printf("dead\n");
#elifdef MARKER
  printf("marker\n");
#endif
  return 0;
}

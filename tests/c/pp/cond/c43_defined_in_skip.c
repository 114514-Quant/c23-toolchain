// FEATURES: pp.if pp.defined pp.nesting
#include <stdio.h>
int main(void) {
#if 0
#define GHOST 1
#endif
#if defined(GHOST)
  printf("bad-ghost\n");
#else
  printf("no-ghost\n");
#endif
#if 1
  printf("alive\n");
#endif
  return 0;
}

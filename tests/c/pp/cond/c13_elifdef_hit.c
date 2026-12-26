// FEATURES: pp.elifdef
#include <stdio.h>
#define HAVE_B
int main(void) {
#ifdef HAVE_A
  printf("a\n");
#elifdef HAVE_B
  printf("b\n");
#endif
  return 0;
}

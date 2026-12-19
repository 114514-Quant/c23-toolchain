// FEATURES: pp.elifdef
#include <stdio.h>
#define HAVE_B
int main(void) {
#ifdef HAVE_A
  printf("a\n");
#elifndef HAVE_B
  printf("b\n");
#else
  printf("else\n");
#endif
  return 0;
}

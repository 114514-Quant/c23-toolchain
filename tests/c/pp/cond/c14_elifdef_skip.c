// FEATURES: pp.elifdef
#include <stdio.h>
#define HAVE_B
int main(void) {
#ifdef HAVE_B
  printf("b-first\n");
#elifdef HAVE_B
  printf("b-second\n");
#endif
  return 0;
}

// FEATURES: pp.elifdef
#include <stdio.h>
int main(void) {
#ifdef HAVE_A
  printf("a\n");
#elifndef HAVE_A
  printf("not-a\n");
#endif
  return 0;
}

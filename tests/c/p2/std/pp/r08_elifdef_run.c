// FEATURES: pp.elifdef
// ORACLE: any
#include <stdio.h>
#define B
int main(void) {
#ifdef A
  printf("a\n");
#elifdef B
  printf("b\n");
#elifndef C
  printf("c\n");
#else
  printf("d\n");
#endif
  return 0;
}

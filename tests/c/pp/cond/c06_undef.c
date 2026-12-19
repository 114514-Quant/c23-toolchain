// FEATURES: pp.ifdef pp.undef
// ORACLE: any
#define M 1
#undef M
#include <stdio.h>
int main(void) {
#ifdef M
  printf("still\n");
#else
  printf("gone\n");
#endif
  return 0;
}

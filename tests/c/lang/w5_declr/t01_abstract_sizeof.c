// FEATURES: lang.decl.abstract-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%zu %zu %zu\n", sizeof(int[10]), sizeof(int *[3]), sizeof(int (*)[4]));
  return 0;
}

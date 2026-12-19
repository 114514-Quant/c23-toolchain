// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int *pick(int *a, int *b) { return *a > *b ? a : b; }
int main(void) {
  int x = 3, y = 9;
  printf("%d\n", *pick(&x, &y));
  return 0;
}

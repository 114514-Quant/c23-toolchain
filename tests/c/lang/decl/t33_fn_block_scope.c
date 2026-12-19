// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int sq(int x) { return x * x; }
int main(void) {
  int sq(int); /* block-scope declaration of a file-scope function */
  printf("%d\n", sq(9));
  return 0;
}

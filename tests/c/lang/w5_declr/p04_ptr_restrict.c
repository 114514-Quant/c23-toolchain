// FEATURES: lang.decl.pointer-declarator
// ORACLE: any
#include <stdio.h>
static int add(int *restrict a, int *restrict b) { return *a + *b; }
int main(void) {
  int x = 20, y = 22;
  int *restrict p = &x;
  *p += 1;
  printf("%d %d\n", add(&x, &y), *p);
  return 0;
}

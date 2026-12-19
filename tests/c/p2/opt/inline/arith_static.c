#include <stdio.h>
// FEATURES: lang.opt.inline lang.func.definition lang.expr.arith lang.decl.storage-static
// ORACLE: any
static int twice(int x) { return 2 * x; }
static int sq(int x) { return x * x; }
int main(void) {
  int a = sq(7);
  int b = twice(a) + sq(3);
  printf("%d %d\n", a, b);
  return 0;
}

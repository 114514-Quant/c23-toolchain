#include <stdio.h>
// FEATURES: lang.opt.inline lang.func.definition lang.expr.arith
// ORACLE: any
static int h(int x) { return x * 3; }
static int g(int x) { return h(x) + 1; }
static int f(int x) { return g(x) * 2; }
int main(void) {
  printf("%d\n", f(4));
  return 0;
}

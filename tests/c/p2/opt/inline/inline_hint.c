#include <stdio.h>
// FEATURES: lang.opt.inline lang.decl.inline lang.func.definition lang.expr.arith
// ORACLE: any
static inline int tri(int n) { return n * (n + 1) / 2; }
static inline int pub(int x) { return tri(x) + tri(x + 1); }
int main(void) {
  printf("%d %d\n", tri(4), pub(3));
  return 0;
}

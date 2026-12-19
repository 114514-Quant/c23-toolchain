// FEATURES: lang.decl.static-local lang.expr.const-expr
// Static locals are initialized with constant expressions.
#include <stdio.h>
int vals(void) {
  static int a = 3 * 4;
  static int b = (1 << 4) - 2;
  static char c = 'A' + 2;
  return a * 100 + b * 10 + (c - 'A');
}
int main(void) {
  printf("%d\n", vals());
  printf("%d\n", vals());
  return 0;
}

#include <stdio.h>
// FEATURES: lang.opt.inline lang.decl.static-local lang.expr.incdec
// ORACLE: any
static int next(void) { static int c = 100; c++; return c; }
int main(void) {
  /* separate statements: the order in which printf's arguments are evaluated is unspecified */
  int a = next();
  int b = next();
  int c = next();
  printf("%d %d %d\n", a, b, c);
  return 0;
}

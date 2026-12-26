// FEATURES: lang.decl.inline lang.decl.unnamed-params lang.decl.function-declarator lang.expr.call
// ORACLE: any
#include <stdio.h>
static int helper(int, int);
static int helper(int a, int b) { return a * 10 + b; }
static inline int triple(int x) { return 3 * x; }
static int unnamed(int a, int, int c) { return a + c; }
int main(void) {
  printf("%d %d %d\n", helper(3, 4), triple(5), unnamed(1, 99, 2));
  return 0;
}

// FEATURES: lang.expr.call lang.func.definition lang.stmt.return lang.expr.arith
// ORACLE: any
#include <stdio.h>
static int square(int x) { return x * x; }
static int add3(int a, int b, int c) { return a + b + c; }
static int compose(int x) { return square(add3(x, 1, 2)); }
static int nest(int x) { return square(square(x) - x); }
int main(void) {
  printf("%d %d %d %d\n", square(7), add3(1, 2, 3), compose(4), nest(5));
  return 0;
}

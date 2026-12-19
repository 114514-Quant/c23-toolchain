#include <stdio.h>
// FEATURES: lang.opt.inline lang.func.recursion lang.expr.arith
// ORACLE: any
static int fact(int n) { return n <= 1 ? 1 : n * fact(n - 1); }
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
int main(void) {
  printf("%d %d\n", fact(6), fib(10));
  return 0;
}

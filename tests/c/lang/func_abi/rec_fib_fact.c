// FEATURES: lang.func.recursion lang.func.definition lang.expr.call lang.stmt.return lang.expr.arith
// ORACLE: any
#include <stdio.h>
static long fib(long n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static long fact(long n) { return n <= 1 ? 1 : n * fact(n - 1); }
int main(void) {
  printf("%ld %ld\n", fib(15), fact(10));
  return 0;
}

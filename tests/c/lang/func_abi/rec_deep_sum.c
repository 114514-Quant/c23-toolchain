// FEATURES: lang.func.recursion lang.expr.call lang.type.int-sizes
// ORACLE: any
#include <stdio.h>
static long sum_to(long n) { return n == 0 ? 0 : n + sum_to(n - 1); }
static long sum_even(long n) { return n <= 0 ? 0 : (n % 2 == 0 ? n : 0) + sum_even(n - 1); }
int main(void) {
  printf("%ld\n", sum_to(10000));
  printf("%ld\n", sum_even(1000));
  return 0;
}

#include <stdio.h>
// FEATURES: lang.opt.inline lang.func.recursion lang.expr.equality
// ORACLE: any
static int is_odd(int n);
static int is_even(int n) { return n == 0 ? 1 : is_odd(n - 1); }
static int is_odd(int n) { return n == 0 ? 0 : is_even(n - 1); }
int main(void) {
  printf("%d %d %d %d\n", is_even(10), is_odd(10), is_even(7), is_odd(7));
  return 0;
}

// FEATURES: lang.func.recursion lang.func.definition lang.expr.call lang.stmt.return
// ORACLE: any
#include <stdio.h>
int is_even(unsigned n);
int is_odd(unsigned n);
int is_even(unsigned n) { return n == 0 ? 1 : is_odd(n - 1); }
int is_odd(unsigned n) { return n == 0 ? 0 : is_even(n - 1); }
int main(void) {
  printf("%d %d %d %d\n", is_even(42), is_odd(42), is_even(99), is_odd(99));
  return 0;
}

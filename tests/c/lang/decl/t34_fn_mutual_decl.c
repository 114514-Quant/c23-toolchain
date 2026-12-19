// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int is_even(int n);
static int is_odd(int n);
static int is_even(int n) { return n == 0 ? 1 : is_odd(n - 1); }
int is_odd(int n) { return n == 0 ? 0 : is_even(n - 1); }
int main(void) {
  printf("%d %d\n", is_even(10), is_odd(7));
  return 0;
}

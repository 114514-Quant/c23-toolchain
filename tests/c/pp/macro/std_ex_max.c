// FEATURES: pp.std-examples pp.func-macro
// MODE: run
// C23 6.10.4.5 EXAMPLE 2: max as a function-like macro; the parentheses
// ensure that the arguments and the resulting expression are bound properly.
#include <stdio.h>
#define max(a, b) ((a) > (b) ? (a) : (b))
int main(void) {
  printf("%d %d %d\n", max(1, 2), max(5, 3), max(-4, -3));
  printf("%d\n", max(max(1, 5), 3));
  return 0;
}

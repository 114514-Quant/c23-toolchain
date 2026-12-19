// FEATURES: lang.expr.logical
// ORACLE: any
#include <stdio.h>
int calls = 0;
int bump(void) { calls++; return 1; }
int zero(void) { calls++; return 0; }
int main(void) {
  /* && short-circuits: rhs not evaluated */
  int r = zero() && bump();
  printf("%d %d\n", r, calls);
  /* || short-circuits when lhs is true */
  r = bump() || zero();
  printf("%d %d\n", r, calls);
  /* rhs evaluated when lhs false */
  r = zero() || bump();
  printf("%d %d\n", r, calls);
  /* rhs not evaluated when lhs true */
  r = bump() && zero();
  printf("%d %d\n", r, calls);
  /* sequence: calls accumulate */
  r = zero() && bump() && bump();
  printf("%d %d\n", r, calls);
  r = zero() || zero() || bump();
  printf("%d %d\n", r, calls);
  return 0;
}

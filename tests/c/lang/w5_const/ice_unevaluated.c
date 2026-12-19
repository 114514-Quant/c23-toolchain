// FEATURES: lang.expr.const-expr
// The operand of sizeof is unevaluated (C23 6.6p3): the comma and
// function-call operators, forbidden in constant expressions, are
// allowed inside it.
#include <stdio.h>
double f(void) { return 1.0; }
int g(void) { return 2; }
int main(void) {
  static int a[sizeof(1, 2)];
  static int b[sizeof(f())];
  static int c[sizeof(g())];
  printf("%u %u %u\n",
         (unsigned)(sizeof a / sizeof *a), (unsigned)(sizeof b / sizeof *b), (unsigned)(sizeof c / sizeof *c));
  return 0;
}

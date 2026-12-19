// FEATURES: lang.expr.const-expr lang.init.static-address lang.expr.string-literal-obj
// MODE: run
// Address constants: a string literal plus an offset, indexing, and a cast stay
// valid static initializers (C11 6.6p7 address constants).
#include <stdio.h>
static const char *p = "abcdef" + 2;
static const char *q = &"abcdef"[3];
static const char *r = (const char *)"abc" + 1;
int main(void) {
  printf("%s %s %s\n", p, q, r);
  return 0;
}

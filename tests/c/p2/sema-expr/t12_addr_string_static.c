// FEATURES: lang.expr.string-literal-obj lang.expr.const-expr
// string literal address as a static initializer (address constant)
#include <stdio.h>
static const char *g = "global string";
static const char *h = "global string";
int main(void) {
  static const char *l = "local string";
  printf("%s|%s|%s\n", g, h, l);
  printf("%d %d\n", g == h, g != l);
  return 0;
}

// FEATURES: lang.decl.enum lang.expr.const-expr
// ORACLE: any
#include <stdio.h>

enum Color { RED, GREEN = 10, BLUE };

int main(void) {
  enum Color c = BLUE;
  _Static_assert(RED == 0, "red");
  _Static_assert(GREEN == 10, "green");
  _Static_assert(BLUE == 11, "blue");
  printf("%d %d %d\n", (int)RED, (int)GREEN, (int)c);
  printf("%d\n", (int)sizeof(enum Color));
  return 0;
}

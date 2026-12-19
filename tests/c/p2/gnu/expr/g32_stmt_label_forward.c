// g32: forward goto to a label defined later inside the same statement expression, and a
// backward goto loop inside a statement expression
// FEATURES: lang.stmt.goto lang.stmt.if lang.gnu.stmt-expr
#include <stdio.h>
int main(void) {
  int a = ({ int i = 0; top: i++; if (i < 4) goto top; i; });
  int b = ({ int x = 10; goto skip; x = 20; skip: x; });
  printf("%d %d\n", a, b);
  return !(a == 4 && b == 10);
}

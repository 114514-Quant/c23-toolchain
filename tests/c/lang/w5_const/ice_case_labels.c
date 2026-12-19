// FEATURES: lang.expr.const-expr lang.stmt.switch
// Case labels are integer constant expressions (C23 6.6p7)
#include <stdio.h>
enum E { E1 = 2 + 3, E2 = E1 * 2 };
static int f(int x) {
  switch (x) {
    case 'a' - 'a': return 100;
    case 1 + 1:     return 200;
    case E1:        return 300;
    case E2 - 4:    return 400;
    default:        return 0;
  }
}
int main(void) {
  printf("%d %d %d %d %d\n", f(0), f(2), f(5), f(6), f(99));
  return 0;
}

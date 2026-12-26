// FEATURES: lang.expr.const-expr lang.type.int-conv
// MODE: run
// Constant expressions in enum values: casts fold ((char)300 == 44), the conditional
// operator folds, and sizeof(int) is an integer constant expression.
#include <stdio.h>
enum { E = (int)(char)300, F = 1 ? 2 : 3, G = sizeof(int) > 2 ? 10 : 20, H = -7 / 2 };
int main(void) {
  printf("%d %d %d %d\n", E, F, G, H);
  return 0;
}

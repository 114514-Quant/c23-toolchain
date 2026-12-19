// FEATURES: lang.expr.conditional lang.expr.const-expr
// ORACLE: any
#include <stdio.h>
enum { E = 5 > 3 ? 10 : 20 };
int main(void) {
  /* conditional in constant expressions */
  _Static_assert(1 ? 1 : 0, "cond");
  _Static_assert((3 < 2 ? 4 : 7) == 7, "cond2");
  int arr[2 > 1 ? 4 : 9];
  printf("%d\n", (int)(sizeof arr / sizeof arr[0]));
  printf("%d\n", E);
  /* case labels need constant expressions */
  int k = 2;
  switch (k) {
    case 1 ? 2 : 3: printf("two\n"); break;
    default: printf("other\n"); break;
  }
  /* static initializer */
  static int s = 0 ? 100 : 200;
  printf("%d\n", s);
  return 0;
}

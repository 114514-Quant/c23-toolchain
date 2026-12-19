// FEATURES: lang.expr.const-expr lang.decl.enum
// Enumerator values are integer constant expressions (C23 6.6p7, 6.7.2.2)
#include <stdio.h>
enum E {
  ONE = 1,
  TWO = ONE + ONE,
  FOUR = TWO * TWO,
  NEG = -3,
  SHIFT = 1 << 4,
  MASK = 0xF0 | 0x0F,
  NEXT,
  TERN = 1 ? 7 : 9
};
int main(void) {
  printf("%d %d %d %d %d %d %d\n", ONE, TWO, FOUR, NEG, SHIFT, MASK, NEXT);
  printf("%d\n", TERN);
  return 0;
}

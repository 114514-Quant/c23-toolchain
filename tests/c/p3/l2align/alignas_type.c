// FEATURES: lang.decl.alignas lang.gnu.attr-aligned
// MODE: run
// ORACLE: gcc
// `_Alignas(type)` on a typedef'd aligned type picks up the typedef's
// alignment; a plain type keeps its natural alignment.
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));

_Alignas(ai8) int buf[2];   /* aligned like ai8: 8 */

int main(void) {
  printf("%zu\n", _Alignof(ai8));
  printf("%zu\n", _Alignof(int));
  printf("%d\n", ((unsigned long)buf % 8) == 0);
  return 0;
}

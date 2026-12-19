// FEATURES: lang.decl.static-assert
// C23 6.7.12: static assertions may appear anywhere a declaration can inside a block.
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 1;
  _Static_assert(1, "before a declaration");
  int b = 2;
  _Static_assert(sizeof(int) == 4, "after a declaration");
  printf("%d %d\n", a, b);
  return 0;
}

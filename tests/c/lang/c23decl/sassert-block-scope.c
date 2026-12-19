// FEATURES: lang.decl.static-assert
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  int x = 3;
  _Static_assert(sizeof(x) == 4, "int");
  _Static_assert(sizeof(x) == sizeof(int), "same");
  {
    _Static_assert(sizeof(long) == 8, "long");
    printf("%d\n", (int)sizeof(x));
  }
  return 0;
}

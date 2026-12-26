// FEATURES: lang.type.enum-fixed
// ORACLE: any
#include <stdio.h>

enum Signed : signed char { LO = -128, HI = 127 };

int main(void) {
  _Static_assert(sizeof(enum Signed) == 1, "size");
  printf("%d %d %d\n", (int)LO, (int)HI, (int)sizeof(enum Signed));
  return 0;
}

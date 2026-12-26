// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
union U { int i; double d; };
constexpr union U U1 = { .i = 7 };
constexpr union U U2 = { .d = 2.5 };
int main(void) {
  printf("%d %d\n", U1.i, (int)(U2.d * 10));
  return 0;
}

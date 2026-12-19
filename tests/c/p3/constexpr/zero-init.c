// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct S { int a; double b; int c[2]; };
constexpr struct S Z = {0};
int main(void) {
  printf("%d %d %d %d\n", Z.a, Z.b == 0.0, Z.c[0], Z.c[1]);
  return 0;
}

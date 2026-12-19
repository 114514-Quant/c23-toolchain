// FEATURES: lang.decl.constexpr
// ORACLE: gcc
#include <stdio.h>
struct A { int v; };
struct B { struct A a; };
struct C { struct B b; };
constexpr struct C X = { { { 9 } } };
static int sv = X.b.a.v;
int main(void) {
  printf("%d %d\n", X.b.a.v, sv);
  return 0;
}

// FEATURES: lang.init.brace-elision
// ORACLE: any
#include <stdio.h>
struct A { int x, y; };
struct B { struct A a; struct A b; };
struct B gb = {1, 2, 3, 4};
int main(void) {
  struct B b = {5, 6, 7};
  printf("%d %d %d %d\n", b.a.x, b.a.y, b.b.x, b.b.y);
  printf("%d %d %d %d\n", gb.a.x, gb.a.y, gb.b.x, gb.b.y);
  return 0;
}

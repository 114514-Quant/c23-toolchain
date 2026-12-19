// FEATURES: lang.decl.tag-scope lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

struct B;              /* forward declaration of the tag (6.7.2.3) */
struct A { int x; struct B *b; };
struct B { int y; struct A *a; };

int main(void) {
  struct A a = { 1, 0 };
  struct B b = { 2, 0 };
  a.b = &b;
  b.a = &a;
  printf("%d %d %d\n", a.x, a.b->y, a.b->a->x);
  return 0;
}

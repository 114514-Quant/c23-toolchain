// FEATURES: lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>

struct Small { int a; int b; };
struct Big { struct Small s; long l; char name[4]; };

int main(void) {
  struct Big x = { { 1, 2 }, 30, "ab" };
  struct Big y = x;   /* whole-struct assignment copies every member */
  y.s.a = 100;
  y.name[0] = 'z';
  printf("%d %d %ld %s\n", x.s.a, y.s.a, y.l, y.name);
  printf("%s %d\n", x.name, x.s.b);
  return 0;
}

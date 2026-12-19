// FEATURES: lang.func.struct-ret lang.decl.struct lang.expr.member lang.type.double-arith
// ORACLE: any
#include <stdio.h>
typedef struct { double a, b; } D2;
static D2 mk(double a, double b) { D2 r = {a, b}; return r; }
static double add(D2 s) { return s.a + s.b; }
int main(void) {
  D2 x = mk(1.5, 2.5);
  printf("%d %d\n", (int)(x.a * 2), (int)(x.b * 2));
  printf("%d\n", (int)add(mk(3.0, 4.5)));
  printf("%d\n", add(x) == 4.0);
  return 0;
}

// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member
// ORACLE: any
#include <stdio.h>
typedef struct { double v; } D1;
static D1 scale(D1 s, double k) { s.v *= k; return s; }
static double use(D1 s) { return s.v * 2; }
int main(void) {
  D1 d = {1.5};
  D1 r = scale(d, 4.0);
  printf("%d %d %d\n", (int)r.v, r.v == 6.0, (int)use(d));
  return 0;
}

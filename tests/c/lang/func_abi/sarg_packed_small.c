// FEATURES: lang.func.struct-arg lang.decl.struct lang.expr.member lang.type.float-arith
// ORACLE: any
#include <stdio.h>
typedef struct { float a, b; } FF;
typedef struct { float f; int i; } FI;
static double use_ff(FF s) { return s.a * 10 + s.b; }
static double use_fi(FI s) { return s.f * 10 + s.i; }
int main(void) {
  FF x = {1.5f, 2.5f};
  FI y = {2.5f, 7};
  double r1 = use_ff(x);
  double r2 = use_fi(y);
  printf("%d %d %d\n", (int)(r1 * 2), r1 == 17.5, (int)r2);
  return 0;
}

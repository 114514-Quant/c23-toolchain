// FEATURES: lang.func.struct-ret lang.decl.struct lang.expr.member lang.type.float-arith
// ORACLE: any
#include <stdio.h>
typedef struct { double v; } D1;
typedef struct { float f; } F1;
static D1 mkd(double v) { D1 r = {v}; return r; }
static F1 mkf(float v) { F1 r = {v}; return r; }
int main(void) {
  D1 a = mkd(2.5);
  F1 b = mkf(1.25f);
  printf("%d %d\n", (int)(a.v * 4), a.v == 2.5);
  printf("%d %d\n", (int)(b.f * 4), b.f == 1.25f);
  return 0;
}

#include <stdio.h>
// FEATURES: lang.opt.ssa lang.opt.o1 lang.decl.struct lang.func.struct-arg
// ORACLE: any
struct P { int x, y; };
int manh(struct P p) { return p.x < 0 ? -p.x : p.x; }
int main(void) {
  struct P a = { -7, 9 };
  printf("%d\n", manh(a));
  return 0;
}

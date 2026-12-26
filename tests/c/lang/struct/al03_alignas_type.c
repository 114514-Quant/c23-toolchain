// FEATURES: lang.decl.alignas lang.decl.alignof lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct P { char c; _Alignas(long double) char t; };
struct Q { _Alignas(2) char a; _Alignas(2) char b; };

int main(void) {
  _Static_assert(_Alignof(struct P) == 16, "P align");
  _Static_assert(offsetof(struct P, t) == 16, "P.t");
  _Static_assert(sizeof(struct P) == 32, "P size");
  _Static_assert(offsetof(struct Q, b) == 2, "Q.b");
  _Static_assert(sizeof(struct Q) == 4, "Q size");
  struct P p = { 'a', 'b' };
  struct Q q = { 1, 2 };
  printf("%d %d %d\n", p.c, p.t, q.a + q.b);
  return 0;
}

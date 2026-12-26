// FEATURES: lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct IC { int i; char c; };
struct SC { short s; char c; };
struct ISC { int i; short s; char c; };

int main(void) {
  _Static_assert(sizeof(struct IC) == 8, "IC");
  _Static_assert(offsetof(struct IC, c) == 4, "IC.c");
  _Static_assert(sizeof(struct SC) == 4, "SC");
  _Static_assert(offsetof(struct SC, c) == 2, "SC.c");
  _Static_assert(sizeof(struct ISC) == 8, "ISC");
  _Static_assert(offsetof(struct ISC, s) == 4, "ISC.s");
  _Static_assert(offsetof(struct ISC, c) == 6, "ISC.c");
  struct IC a = { 1000, 'e' };
  struct SC b = { 500, 'f' };
  struct ISC c = { 1, 2, 3 };
  printf("%d %d %d\n", a.i, a.c, (int)sizeof(struct IC));
  printf("%d %d %d\n", b.s, b.c, (int)sizeof(struct SC));
  printf("%d %d %d %d\n", c.i, c.s, c.c, (int)sizeof(struct ISC));
  return 0;
}

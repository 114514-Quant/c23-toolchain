// FEATURES: lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Inner { char x; int y; };
struct Outer { char lead; struct Inner in; char tail; };

int main(void) {
  _Static_assert(sizeof(struct Inner) == 8, "inner");
  _Static_assert(sizeof(struct Outer) == 16, "outer");
  _Static_assert(offsetof(struct Outer, lead) == 0, "lead");
  _Static_assert(offsetof(struct Outer, in) == 4, "in");
  _Static_assert(offsetof(struct Outer, tail) == 12, "tail");
  _Static_assert(offsetof(struct Outer, in.y) == 8, "in.y");
  struct Outer o = { 1, { 2, 3 }, 4 };
  printf("%d %d %d %d\n", o.lead, o.in.x, o.in.y, o.tail);
  struct Outer *p = &o;
  printf("%d %d\n", (int)sizeof p->in, p->in.y + o.tail);
  return 0;
}

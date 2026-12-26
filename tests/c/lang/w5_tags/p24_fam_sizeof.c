// FEATURES: lang.decl.flex-array lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct A { short n; char d[]; };
struct B { short n; short d[]; };
struct C { short n; int d[]; };

int main(void) {
  _Static_assert(sizeof(struct A) == 2, "A");
  _Static_assert(sizeof(struct B) == 2, "B");
  _Static_assert(sizeof(struct C) == 4, "C");
  _Static_assert(offsetof(struct C, d) == 4, "C.d");
  printf("%d %d %d\n", (int)sizeof(struct A), (int)sizeof(struct B), (int)sizeof(struct C));
  return 0;
}

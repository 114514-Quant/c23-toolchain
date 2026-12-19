// FEATURES: lang.decl.flex-array lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct VecC { int n; char d[]; };
struct VecI { int n; int d[]; };
struct VecL { int n; long d[]; };

int main(void) {
  /* the flexible array member has size 0 for sizeof; the struct keeps its own alignment */
  _Static_assert(sizeof(struct VecC) == 4, "vecC");
  _Static_assert(offsetof(struct VecC, d) == 4, "vecC.d");
  _Static_assert(sizeof(struct VecI) == 4, "vecI");
  _Static_assert(offsetof(struct VecI, d) == 4, "vecI.d");
  _Static_assert(sizeof(struct VecL) == 8, "vecL");
  _Static_assert(offsetof(struct VecL, d) == 8, "vecL.d");
  printf("%d %d %d\n", (int)sizeof(struct VecC), (int)sizeof(struct VecI), (int)sizeof(struct VecL));
  return 0;
}

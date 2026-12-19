// FEATURES: lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct WithArr { char c[3]; int i; char name[9]; };

int main(void) {
  _Static_assert(sizeof(struct WithArr) == 20, "size");
  _Static_assert(offsetof(struct WithArr, c) == 0, "c");
  _Static_assert(offsetof(struct WithArr, i) == 4, "i");
  _Static_assert(offsetof(struct WithArr, name) == 8, "name");
  struct WithArr w = { { 1, 2, 3 }, 42, "hi" };
  printf("%d %d %d %d\n", w.c[0], w.c[1], w.c[2], w.i);
  printf("%s %d\n", w.name, (int)sizeof w.name);
  return 0;
}

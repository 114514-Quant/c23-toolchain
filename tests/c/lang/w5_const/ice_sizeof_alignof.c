// FEATURES: lang.expr.const-expr lang.expr.sizeof lang.decl.alignof
// sizeof and _Alignof in integer constant expressions
#include <stdio.h>
int a[sizeof(long)];
int b[_Alignof(double)];
int c[sizeof(struct { char c; int i; })];
struct S { char c; double d; };
int d[sizeof(struct S)];
int main(void) {
  _Static_assert(sizeof(int) == 4, "int");
  _Static_assert(sizeof(long) == 8, "long");
  _Static_assert(sizeof(void *) == 8, "ptr");
  _Static_assert(_Alignof(int) == 4, "al4");
  _Static_assert(_Alignof(char) == 1, "al1");
  _Static_assert(_Alignof(long) == 8, "al8");
  _Static_assert(sizeof(struct S) == 16, "s16");
  printf("%zu %zu %zu %zu\n",
         sizeof a / sizeof *a, sizeof b / sizeof *b,
         sizeof c / sizeof *c, sizeof d / sizeof *d);
  return 0;
}

// FEATURES: lang.decl.tag-scope lang.decl.struct lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct S { int x; }; /* outer S */

int main(void) {
  _Static_assert(sizeof(struct S) == 4, "outer S");
  {
    struct S { long x; long y; }; /* inner S shadows outer */
    _Static_assert(sizeof(struct S) == 16, "inner S");
    struct S s = { 1, 2 };
    printf("%ld %ld\n", s.x, s.y);
  }
  _Static_assert(sizeof(struct S) == 4, "outer S again");
  struct S s = { 7 };
  printf("%d\n", s.x);
  return 0;
}

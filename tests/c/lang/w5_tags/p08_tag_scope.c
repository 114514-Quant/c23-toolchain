// FEATURES: lang.decl.tag-scope lang.decl.union lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

struct T { int a; };          /* file-scope T */

int main(void) {
  _Static_assert(sizeof(struct T) == 4, "outer");
  {
    struct T { long a; long b; };   /* block-scope T hides the outer one */
    _Static_assert(sizeof(struct T) == 16, "inner");
    struct T t = { 5, 6 };
    printf("%ld %ld\n", t.a, t.a * 0 + t.b);
  }
  struct T t = { 9 };
  printf("%d\n", t.a);
  return 0;
}

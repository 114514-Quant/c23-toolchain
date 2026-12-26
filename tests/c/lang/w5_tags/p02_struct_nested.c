// FEATURES: lang.decl.struct lang.expr.member lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct Inner { char a; short b; };
struct Outer { int tag; struct Inner in; struct Inner *pin; };

int main(void) {
  struct Inner i = { 'a', 300 };
  struct Outer o = { 7, { 'b', 400 }, 0 };
  o.pin = &i;
  _Static_assert(sizeof(struct Inner) == 4, "inner");
  printf("%d %d %d\n", o.in.a, o.in.b, o.tag);
  printf("%d %d\n", o.pin->b, (int)offsetof(struct Outer, in));
  return 0;
}

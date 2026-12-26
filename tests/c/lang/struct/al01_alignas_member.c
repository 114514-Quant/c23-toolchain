// FEATURES: lang.decl.alignas lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct A { char c; _Alignas(16) long l; };
struct B { char c; char d; _Alignas(8) short s; };

int main(void) {
  _Static_assert(offsetof(struct A, l) == 16, "A.l");
  _Static_assert(sizeof(struct A) == 32, "A size");
  _Static_assert(_Alignof(struct A) == 16, "A align");
  _Static_assert(offsetof(struct B, s) == 8, "B.s");
  _Static_assert(sizeof(struct B) == 16, "B size");
  struct A a = { 'x', 123456789L };
  struct B b = { 1, 2, 300 };
  printf("%d %ld\n", a.c, a.l);
  printf("%d %d %d\n", b.c, b.d, b.s);
  return 0;
}

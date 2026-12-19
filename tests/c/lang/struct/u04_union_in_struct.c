// FEATURES: lang.decl.union lang.decl.struct lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

union Mixed { struct { short a; short b; } pair; int whole; };
struct HoldsUnion { char tag; union { int i; float f; } u; };

int main(void) {
  _Static_assert(sizeof(union Mixed) == 4, "mixed");
  _Static_assert(sizeof(struct HoldsUnion) == 8, "holds");
  _Static_assert(_Alignof(struct HoldsUnion) == 4, "holds align");
  _Static_assert(offsetof(struct HoldsUnion, u) == 4, "u at 4");
  union Mixed m;
  m.pair.a = 0x1111;
  m.pair.b = 0x2222;
  printf("%u\n", m.whole);
  m.whole = 0x00030004;
  printf("%d %d\n", m.pair.a, m.pair.b);
  struct HoldsUnion h;
  h.tag = 'T';
  h.u.i = 77;
  printf("%c %d %d\n", h.tag, h.u.i, (int)sizeof h.u);
  return 0;
}

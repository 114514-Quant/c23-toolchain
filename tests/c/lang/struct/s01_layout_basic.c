// FEATURES: lang.decl.struct lang.expr.sizeof lang.expr.offsetof lang.decl.static-assert
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct AB { char a; int b; };
struct CD { char c; char d; short s; };

int main(void) {
  _Static_assert(sizeof(struct AB) == 8, "AB size");
  _Static_assert(_Alignof(struct AB) == 4, "AB align");
  _Static_assert(offsetof(struct AB, a) == 0, "a at 0");
  _Static_assert(offsetof(struct AB, b) == 4, "b at 4");
  _Static_assert(sizeof(struct CD) == 4, "CD size");
  _Static_assert(offsetof(struct CD, c) == 0, "c at 0");
  _Static_assert(offsetof(struct CD, d) == 1, "d at 1");
  _Static_assert(offsetof(struct CD, s) == 2, "s at 2");
  struct AB ab = { 'x', 12345 };
  struct CD cd = { 1, 2, 300 };
  printf("%d %d %d\n", (int)sizeof(struct AB), ab.a, ab.b);
  printf("%d %d %d %d\n", (int)sizeof(struct CD), cd.c, cd.d, cd.s);
  return 0;
}

// FEATURES: lang.decl.struct lang.expr.sizeof lang.type.long-double
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct LD1 { char c; long double ld; };
struct LD2 { long double ld; char c; };

int main(void) {
  _Static_assert(_Alignof(long double) == 16, "ld align");
  _Static_assert(sizeof(long double) == 16, "ld size");
  _Static_assert(_Alignof(struct LD1) == 16, "struct align");
  _Static_assert(sizeof(struct LD1) == 32, "LD1 size");
  _Static_assert(sizeof(struct LD2) == 32, "LD2 size");
  _Static_assert(offsetof(struct LD1, ld) == 16, "ld at 16");
  _Static_assert(offsetof(struct LD2, c) == 16, "c at 16");
  struct LD1 v = { 'a', 3 };
  printf("%d %d %d\n", (int)sizeof(struct LD1), v.c, (int)(v.ld == 3.0L));
  return 0;
}

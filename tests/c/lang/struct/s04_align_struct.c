// FEATURES: lang.decl.struct lang.decl.alignof lang.expr.sizeof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct CD { char c; double d; };
struct DC { double d; char c; };
struct SS { char c; short s; };

int main(void) {
  _Static_assert(_Alignof(struct CD) == 8, "align 8");
  _Static_assert(sizeof(struct CD) == 16, "CD size");
  _Static_assert(sizeof(struct DC) == 16, "DC size");
  _Static_assert(offsetof(struct CD, d) == 8, "d at 8");
  _Static_assert(_Alignof(struct SS) == 2, "align 2");
  _Static_assert(sizeof(struct SS) == 4, "SS size");
  struct CD cd = { 1.5, 'q' };
  struct DC dc = { 2.5, 'z' };
  printf("%d %c\n", (int)sizeof(struct CD), cd.c);
  printf("%c %d\n", dc.c, (int)sizeof(struct DC));
  return 0;
}

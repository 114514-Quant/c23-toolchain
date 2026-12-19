// FEATURES: lang.decl.bitfield lang.expr.sizeof lang.expr.offsetof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

struct M1 { int a : 5; char c; };
struct M2 { char c; int a : 5; };

int main(void) {
  /* a:5 occupies bits 0..4 of the first unit; c fits at byte 1 */
  _Static_assert(offsetof(struct M1, c) == 1, "M1.c");
  _Static_assert(sizeof(struct M1) == 4, "M1");
  /* the int bit-field unit starts at byte 0: c at byte 0, a packs at bit 8 */
  _Static_assert(sizeof(struct M2) == 4, "M2");
  struct M1 x;
  x.a = 19;
  x.c = 'z';
  printf("%d %c %d\n", x.a, x.c, (int)sizeof(struct M1));
  struct M2 y;
  y.c = 'q';
  y.a = -3;
  printf("%d %c %d\n", y.a, y.c, (int)sizeof(struct M2));
  return 0;
}

/* L3-DBG2-CG: union types and union-typed members. */
#include <stdio.h>
union Val { int i; unsigned u; char bytes[4]; };
struct tagged { union Val v; int kind; };
int main(void) {
  union Val u;
  u.i = 0x01020304;
  struct tagged t;
  t.v.u = 1000u;
  t.kind = 2;
  printf("%d %u %d\n", u.i & 0xff, t.v.u, t.kind);
  return 0;
}
/* EXPECT: 4 1000 2 */

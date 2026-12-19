// FEATURES: lang.decl.union lang.init.union lang.expr.assign
// ORACLE: any
#include <stdio.h>

union U { int i; char c[4]; };

union U mk(int v) { union U u; u.i = v; return u; }

int main(void) {
  union U a = { 0x41424344 };
  union U b;
  b = a; /* union assignment copies the bytes of the object representation */
  printf("%d %d %d %d\n", b.c[0], b.c[1], b.c[2], b.c[3]);
  union U c = mk(0x0A0B0C0D);
  printf("%d\n", c.i);
  a.i = 5;
  printf("%d %d\n", a.i, b.i);
  return 0;
}

// FEATURES: lang.init.union lang.decl.union lang.expr.member
// ORACLE: any
#include <stdio.h>

union U { int i; char c[4]; unsigned u; };

int main(void) {
  union U a = { 0x41424344 }; /* initializes first member */
  union U b = { .c = { 1, 2, 3, 4 } };
  union U c = { .u = 300 };
  printf("%d %d\n", a.i, b.c[0] + b.c[3]);
  printf("%u %d\n", c.u, c.i);
  return 0;
}

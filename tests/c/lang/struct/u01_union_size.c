// FEATURES: lang.decl.union lang.expr.sizeof lang.decl.alignof
// ORACLE: any
#include <stdio.h>
#include <stddef.h>

union U1 { char c; };
union U2 { char c; short s; };
union U3 { char c; int i; };
union U4 { char c; double d; };
union U5 { char c; long double ld; };

int main(void) {
  _Static_assert(sizeof(union U1) == 1, "u1");
  _Static_assert(sizeof(union U2) == 2, "u2");
  _Static_assert(sizeof(union U3) == 4, "u3");
  _Static_assert(sizeof(union U4) == 8, "u4");
  _Static_assert(sizeof(union U5) == 16, "u5");
  _Static_assert(_Alignof(union U3) == 4, "u3 align");
  _Static_assert(_Alignof(union U5) == 16, "u5 align");
  union U3 u;
  u.i = 0x01020304;
  printf("%d %d %d\n", (int)sizeof(union U3), u.c, (int)sizeof u);
  return 0;
}

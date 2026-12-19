// FEATURES: lang.decl.union lang.expr.sizeof
// ORACLE: any
#include <stdio.h>

union U1 { char c; };
union U2 { char c; short s; };
union U3 { char c; double d; };
union U4 { char c; int i; char s[9]; };

int main(void) {
  printf("%d %d %d %d\n", (int)sizeof(union U1), (int)sizeof(union U2),
         (int)sizeof(union U3), (int)sizeof(union U4));
  printf("%d %d\n", (int)_Alignof(union U2), (int)_Alignof(union U3));
  return 0;
}

// FEATURES: lang.type.qualifiers lang.decl.struct
// ORACLE: gcc
// restrict-qualified pointer members are valid.
#include <stdio.h>
struct S { int * restrict p; int n; };
int main(void) {
  int v = 6;
  struct S s = { &v, 1 };
  printf("%d\n", *s.p);
  return 0;
}

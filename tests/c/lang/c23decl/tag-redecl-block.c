// FEATURES: lang.decl.tag-redecl-c23
// MODE: run
// ORACLE: gcc
#include <stdio.h>
struct S { int a; };
int main(void) {
  struct S { int a; int b; }; /* inner-scope redefinition */
  struct S s = { 1, 2 };
  printf("%d %d\n", s.a, s.b);
  return 0;
}

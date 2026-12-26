// FEATURES: lang.type.qualifiers lang.decl.pointer-declarator
// ORACLE: gcc
// restrict in a pointer-to-pointer declarator chain.
#include <stdio.h>
int main(void) {
  int x = 6;
  int * restrict p = &x;
  int * restrict * restrict pp = &p;
  printf("%d\n", **pp);
  return 0;
}

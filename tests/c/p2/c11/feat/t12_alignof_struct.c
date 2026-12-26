// FEATURES: lang.decl.alignof lang.decl.struct lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Alignof on structure types.
#include <stdio.h>
struct A { char c; };
struct B { char c; int i; };
struct C { int i; double d; };
int main(void) {
  printf("%d %d %d\n", (int)_Alignof(struct A), (int)_Alignof(struct B),
         (int)_Alignof(struct C));
  return 0;
}


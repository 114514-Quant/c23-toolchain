// FEATURES: lang.expr.generic lang.decl.func-ptr lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A function designator converts to a function pointer.
#include <stdio.h>
int f(void) { return 1; }
int main(void) {
  printf("%d\n", _Generic(f, int (*)(void): 1, int: 2, default: 3));
  return 0;
}


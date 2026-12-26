// FEATURES: lang.expr.generic lang.type.pointer-conv lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// An array lvalue converts to a pointer in _Generic (lvalue conversion).
#include <stdio.h>
int main(void) {
  char buf[4];
  printf("%d\n", _Generic(buf, char *: 1, int *: 2, default: 3));
  return 0;
}


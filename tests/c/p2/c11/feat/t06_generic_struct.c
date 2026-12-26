// FEATURES: lang.expr.generic lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// _Generic on a structure type.
#include <stdio.h>
struct P { int x; };
int main(void) {
  printf("%d\n", _Generic((struct P){0}, struct P: 1, default: 2));
  return 0;
}


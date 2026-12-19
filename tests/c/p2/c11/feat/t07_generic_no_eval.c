// FEATURES: lang.expr.generic lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The controlling expression of _Generic is not evaluated.
#include <stdio.h>
int calls = 0;
int side(void) { calls++; return 0; }
int main(void) {
  int r = _Generic(side(), int: 1, default: 2);
  printf("%d %d\n", r, calls);
  return 0;
}


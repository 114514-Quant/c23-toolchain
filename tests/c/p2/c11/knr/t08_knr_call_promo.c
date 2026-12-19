// FEATURES: lang.std.knr-def lang.type.promotion lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// The call happens with only the non-prototype declaration in scope, so the
// char/short arguments are promoted to int before the old-style definition
// receives them.
#include <stdio.h>
int total();
int main(void) {
  char c = 40;
  short s = 2;
  printf("%d\n", total(c, s));
  return 0;
}
int total(a, b) int a; int b; { return a + b; }


// FEATURES: lang.std.knr-def lang.type.promotion lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// char/short parameters of an old-style definition are promoted to int in
// the function's type (C11 6.9.1p10); the parameter objects keep the
// declared types.
#include <stdio.h>
int total(a, b) char a; short b; { return a + b; }
int main(void) {
  char c = 100;
  short s = 300;
  printf("%d\n", total(c, s));
  return 0;
}

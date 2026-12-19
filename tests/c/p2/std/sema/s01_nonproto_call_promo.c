// FEATURES: lang.std.nonproto-decl lang.std.c11-mode lang.type.promotion
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Default argument promotions at a call whose only declaration is the
// unprototyped `int add();` (C11 6.5.2.2p6, 6.3.1.1p2).
#include <stdio.h>
int add();
int main(void) {
  char c = 40;
  short s = 2;
  printf("%d\n", add(c, s));
  return 0;
}
int add(a, b) int a; int b; { return a + b; }

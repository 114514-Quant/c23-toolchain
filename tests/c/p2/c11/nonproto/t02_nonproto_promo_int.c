// FEATURES: lang.std.nonproto-decl lang.type.promotion lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Default argument promotions (C11 6.5.2.2p6): char/short arguments are
// promoted to int when the called function has no prototype in scope.
#include <stdio.h>
int add();
int main(void) {
  char c = 100;
  short s = 300;
  printf("%d\n", add(c, s));
  return 0;
}
int add(int a, int b) { return a + b; }


// FEATURES: lang.std.nonproto-decl lang.std.c17-mode
// MODE: run
// CFLAGS: -std=c17
// ORACLE: any
// Same semantics in C17: unprototyped call with default promotions.
#include <stdio.h>
int sub();
int main(void) {
  char a = 50;
  printf("%d\n", sub(a, 20));
  return 0;
}
int sub(a, b) int a; int b; { return a - b; }

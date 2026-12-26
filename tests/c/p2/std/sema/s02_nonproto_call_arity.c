// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// With only the unprototyped declaration in scope the call is not checked
// against the later prototype's parameter count (C11 6.5.2.2p6).
#include <stdio.h>
int sum3();
int main(void) {
  printf("%d\n", sum3(1, 2, 3));
  return 0;
}
int sum3(int a, int b, int c) { return a + b + c; }

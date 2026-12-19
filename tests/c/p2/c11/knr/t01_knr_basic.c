// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Old-style (K&R) definition: parameter types are declared in the
// declaration list after the declarator (C11 6.9.1p7).
#include <stdio.h>
int add(a, b) int a; int b; { return a + b; }
int main(void) {
  printf("%d\n", add(6, 7));
  return 0;
}


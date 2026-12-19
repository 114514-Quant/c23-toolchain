// FEATURES: lang.std.nonproto-decl lang.std.c11-mode lang.func.definition
// CFLAGS: -std=c11
// ORACLE: any
// int f(); declares a function without a prototype (C11 6.7.6.3p14);
// the call below passes arguments even though no parameter types are declared.
#include <stdio.h>
int add();
int main(void) {
  printf("%d\n", add(3, 4));
  return 0;
}
int add(int a, int b) { return a + b; }


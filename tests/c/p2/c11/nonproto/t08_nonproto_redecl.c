// FEATURES: lang.std.nonproto-decl lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// Repeating the non-prototype declaration is allowed; the later definition
// with a prototype is compatible with it (C11 6.7.6.3p15).
#include <stdio.h>
int f();
int f();
int main(void) {
  printf("%d\n", f(14));
  return 0;
}
int f(int a) { return a * 3; }


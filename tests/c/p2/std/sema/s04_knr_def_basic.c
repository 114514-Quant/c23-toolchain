// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Old-style definition: parameter types come from the declaration list.
#include <stdio.h>
int add(a, b) int a; int b; { return a + b; }
int main(void) {
  printf("%d\n", add(20, 22));
  return 0;
}

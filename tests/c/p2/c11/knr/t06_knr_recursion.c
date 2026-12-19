// FEATURES: lang.std.knr-def lang.func.recursion lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// A recursive old-style definition.
#include <stdio.h>
unsigned fact(n) unsigned n; { return n <= 1 ? 1u : n * fact(n - 1); }
int main(void) {
  printf("%u\n", fact(6));
  return 0;
}


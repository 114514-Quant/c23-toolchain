// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A recursive old-style definition.
#include <stdio.h>
int fact(n) int n; { return n <= 1 ? 1 : n * fact(n - 1); }
int main(void) {
  printf("%d\n", fact(6));
  return 0;
}

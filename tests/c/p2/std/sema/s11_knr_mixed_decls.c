// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Old-style definition with mixed identifier-list and declared parameters.
#include <stdio.h>
int mix(a, b) int a; char *b; { return a + b[0]; }
int main(void) {
  printf("%d\n", mix(60, "x"));
  return 0;
}

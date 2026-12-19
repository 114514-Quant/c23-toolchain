// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Pointer parameters in an old-style definition.
#include <stdio.h>
int first(a, b) char *a; int *b; { return a[0] + *b; }
int main(void) {
  int n = 7;
  printf("%d\n", first("hello", &n));
  return 0;
}

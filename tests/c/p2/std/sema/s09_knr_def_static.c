// FEATURES: lang.std.knr-def lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// A static old-style definition has internal linkage.
#include <stdio.h>
static int twice(x) int x; { return 2 * x; }
int main(void) {
  printf("%d\n", twice(21));
  return 0;
}

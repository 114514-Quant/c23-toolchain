// FEATURES: lang.std.knr-def lang.std.c17-mode
// MODE: run
// CFLAGS: -std=c17
// ORACLE: any
// Old-style definitions work in C17 mode too.
#include <stdio.h>
static long scale(x, k) long x; int k; { return x * k; }
int main(void) {
  printf("%ld\n", scale(100, 3));
  return 0;
}

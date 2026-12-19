// FEATURES: lang.std.knr-def lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// long parameters in an old-style definition.
#include <stdio.h>
long dbl();
int main(void) {
  printf("%ld\n", dbl(21L));
  return 0;
}
long dbl(v) long v; { return v * 2; }


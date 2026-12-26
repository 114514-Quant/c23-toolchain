// FEATURES: lang.std.knr-def lang.type.promotion lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// Inside the body the parameter objects keep their declared (narrow) types;
// only the function's type uses the promoted types.
#include <stdio.h>
int narrow(c, s) char c; short s; { return sizeof(c) + sizeof(s); }
int main(void) {
  printf("%d\n", narrow(1, 2));
  return 0;
}

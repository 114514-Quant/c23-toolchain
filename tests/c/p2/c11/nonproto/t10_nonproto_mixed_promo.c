// FEATURES: lang.std.nonproto-decl lang.type.promotion lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: any
// One call, three promotions: char -> int, float -> double, long unchanged.
#include <stdio.h>
int classify();
int main(void) {
  char c = 3;
  float f = 5.5f;
  long l = 6;
  printf("%d\n", classify(c, f, l));
  return 0;
}
int classify(int i, double d, long l) { return i * 100 + (int)d * 10 + (int)l; }


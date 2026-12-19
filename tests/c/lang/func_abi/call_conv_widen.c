// FEATURES: lang.func.prototype-conv lang.type.promotion lang.type.char-signed lang.type.int-sizes
// ORACLE: any
#include <stdio.h>
static long widen(char c, short s, int i) { return (long)c * 1000000 + (long)s * 1000 + i; }
static double widen_f(float f, int i) { return f * 100 + i; }
int main(void) {
  char c = 100;
  short s = 30000;
  int i = 7;
  printf("%ld\n", widen(c, s, i));
  float f = 1.5f;
  double d = widen_f(f, 21);
  printf("%d %d\n", (int)d, d == 171.0);
  return 0;
}

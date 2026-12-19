// v06: ++/-- on a volatile object: postfix returns the old value, the update is
// one read plus one write, and no increment may be optimized away.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int g = 5;
int main(void) {
  int a = g++;
  int b = ++g;
  int c = g--;
  int d = --g;
  printf("%d %d %d %d %d\n", a, b, c, d, g);
  return 0;
}

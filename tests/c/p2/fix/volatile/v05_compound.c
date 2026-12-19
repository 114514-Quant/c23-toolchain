// v05: compound assignment on a volatile object is one read followed by one
// write (C23 6.5.16.2), not an atomic read-modify-write and not a folded
// constant update.
// FEATURES: lang.type.qualifiers libc.stdio.printf
// MODE: run
#include <stdio.h>
volatile int g = 1;
int main(void) {
  g += 3;
  int a = g;
  g *= 2;
  int b = g;
  g -= 5;
  printf("%d %d %d\n", a, b, g);
  return 0;
}

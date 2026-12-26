// FEATURES: lang.decl.static-local
// Two static locals in one function, with a reset path.
#include <stdio.h>
int pair(int reset) {
  static int s1 = 0;
  static int s2 = 10;
  if (reset) { s1 = 0; s2 = 10; }
  s1++; s2 += 2;
  return s1 * 100 + s2;
}
int main(void) {
  int a = pair(0);
  int b = pair(0);
  int c = pair(1);
  int d = pair(0);
  printf("%d %d %d %d\n", a, b, c, d);
  return 0;
}

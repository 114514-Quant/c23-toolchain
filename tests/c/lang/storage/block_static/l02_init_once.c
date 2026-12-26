// FEATURES: lang.decl.static-local
// A block-scope static object is initialized once, not on every call.
#include <stdio.h>
int step(void) { static int x = 100; x += 5; return x; }
int main(void) {
  int a = step();
  int b = step();
  int c = step();
  printf("%d %d %d\n", a, b, c);
  return 0;
}

// FEATURES: lang.decl.static-local
// A block-scope static object keeps its value between calls.
#include <stdio.h>
int next(void) { static int n = 0; return ++n; }
int main(void) {
  int a = next();
  int b = next();
  int c = next();
  printf("%d %d %d\n", a, b, c);
  return 0;
}

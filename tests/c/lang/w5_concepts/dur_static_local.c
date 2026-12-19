// FEATURES: lang.decl.static-local
// MODE: run
// 6.2.4p3 - a static object keeps its value between calls and is
// initialized once
#include <stdio.h>
int next(void) {
  static int n = 0;
  n++;
  return n;
}
int main(void) {
  next(); next(); next();
  printf("%d\n", next());
  return 0;
}

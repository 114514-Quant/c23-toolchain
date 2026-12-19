// FEATURES: lang.decl.static-local lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
int next(void) {
  static int counter;
  static int started = 100;
  counter++;
  started += 1;
  return counter + started * 1000;
}
int main(void) {
  int r1 = next();
  int r2 = next();
  int r3 = next();
  printf("%d %d %d\n", r1, r2, r3);
  return 0;
}

// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: any
#include <stdio.h>
int main(void) {
  long v = 1;
  int i = 2;
  __typeof__(v) lv = 3;
  int r = _Generic(lv, long: 1, int: 2, default: 3) + _Generic(i, int: 10, default: 20);
  printf("%d %ld\n", r, (long)lv);
  return 0;
}

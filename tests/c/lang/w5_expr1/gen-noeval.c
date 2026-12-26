// FEATURES: lang.expr.generic
// ORACLE: any
#include <stdio.h>
int calls = 0;
int bump(void) { calls++; return 9; }
int main(void) {
  /* C23 6.5.1.1: the controlling expression and unselected associations
     are not evaluated */
  int r = _Generic(1, int: 1, long: bump(), default: bump());
  printf("%d %d\n", r, calls);
  return 0;
}

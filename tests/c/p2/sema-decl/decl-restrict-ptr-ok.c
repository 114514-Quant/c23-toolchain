// FEATURES: lang.type.qualifiers
// ORACLE: gcc
// restrict on a pointer object is valid and does not change semantics here.
#include <stdio.h>
int main(void) {
  int x = 4, y = 5;
  int * restrict p = &x;
  int * restrict q = &y;
  *p += 1;
  *q += 10;
  printf("%d %d\n", x, y);
  return 0;
}

// FEATURES: lang.expr.generic
// ORACLE: any
#include <stdio.h>
int main(void) {
  const int ci = 5;
  int a[3] = {1, 2, 3};
  /* lvalue conversion drops top-level qualifiers; arrays decay */
  printf("%d %d %d\n",
         _Generic(ci, int: 1, const int: 2, default: 0),
         _Generic(a, int *: 1, int[3]: 2, default: 0),
         _Generic("hi", char *: 3, const char *: 4, default: 0));
  return 0;
}

// FEATURES: lang.expr.generic
// ORACLE: any
#include <stdio.h>
int main(void) {
  int i = 1;
  long l = 2;
  char c = 3;
  double d = 4;
  printf("%d %d %d %d\n",
         _Generic(i, int: 1, long: 2, double: 3, char: 4, default: 0),
         _Generic(l, int: 1, long: 2, double: 3, char: 4, default: 0),
         _Generic(c, int: 1, long: 2, double: 3, char: 4, default: 0),
         _Generic(d, int: 1, long: 2, double: 3, char: 4, default: 0));
  return 0;
}

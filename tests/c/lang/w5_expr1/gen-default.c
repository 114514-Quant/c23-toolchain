// FEATURES: lang.expr.generic
// ORACLE: any
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n",
         _Generic(1.0f, int: 1, double: 2, default: 3),
         _Generic(1u, int: 1, unsigned int: 2, default: 3),
         _Generic('x', int: 1, char: 2, default: 3));
  return 0;
}

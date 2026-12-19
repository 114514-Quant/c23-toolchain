// FEATURES: lang.expr.div-mod lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int ok = 1;
  int vals[8] = {7, -7, 13, -13, 100, -100, 1, -1};
  int divs[3] = {3, -3, 7};
  for (int i = 0; i < 8; i++)
    for (int j = 0; j < 3; j++) {
      int a = vals[i], b = divs[j];
      if ((a / b) * b + a % b != a) ok = 0;
    }
  printf("%d\n", ok);
  return 0;
}

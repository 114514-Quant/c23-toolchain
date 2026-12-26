// FEATURES: lang.expr.div-mod lang.expr.arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int ok = 1;
  int vals[6] = {17, -17, 100, -100, 7, -1};
  int divs[4] = {3, -3, 13, -13};
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 4; j++) {
      int a = vals[i], b = divs[j];
      /* C23 6.5.5p6: (a/b)*b + a%b == a */
      if ((a / b) * b + a % b != a) ok = 0;
      /* |a%b| < |b| */
      int r = a % b, ab = b < 0 ? -b : b, ar = r < 0 ? -r : r;
      if (ar >= ab) ok = 0;
    }
  printf("%d\n", ok);
  return 0;
}

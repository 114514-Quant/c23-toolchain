// FEATURES: lang.expr.incdec
// ORACLE: any
#include <stdio.h>
int add(int a, int b) { return a + b; }
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *p = a;
  p++;
  int x = *p;   /* 2 */
  ++p;
  int y = *p;   /* 3 */
  p--;
  int z = *p;   /* 2 */
  printf("%d %d %d %d\n", x, y, z, (int)(a + 3 - p));
  return 0;
}

// FEATURES: lang.expr.incdec
// ORACLE: any
#include <stdio.h>
int main(void) {
  int i = 5;
  int j = i++;   /* j=5, i=6 */
  int k = i--;   /* k=6, i=5 */
  printf("%d %d %d\n", i, j, k);
  int x = 10;
  int y = x++ * 2;  /* y=20, x=11 */
  int z = x-- * 2;  /* z=22, x=10 */
  printf("%d %d %d\n", x, y, z);
  return 0;
}

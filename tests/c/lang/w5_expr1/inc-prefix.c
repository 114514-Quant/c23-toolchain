// FEATURES: lang.expr.incdec
// ORACLE: any
#include <stdio.h>
int main(void) {
  int i = 5;
  int j = ++i;   /* i=6, j=6 */
  int k = --i;   /* i=5, k=5 */
  printf("%d %d %d\n", i, j, k);
  int x = 1;
  int y = ++x + 10;   /* x=2, y=12 */
  int z = --x + 100;  /* x=1, z=101 */
  printf("%d %d %d\n", x, y, z);
  return 0;
}

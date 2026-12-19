// FEATURES: lang.expr.arith lang.expr.bitwise lang.expr.relational lang.expr.logical
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* full precedence chain: arithmetic > shift > relational > equality > & ^ | && || */
  printf("%d\n", 1 + 2 << 3);          /* (1+2)<<3 = 24 */
  printf("%d\n", 1 << 3 + 1);           /* 1<<4 = 16 */
  printf("%d\n", 4 & 3 == 3);           /* 4 & (3==3) = 4 & 1 = 0 */
  printf("%d\n", 1 | 2 ^ 3 & 5);        /* 1|(2^(3&5)) = 1|(2^1) = 3 */
  printf("%d\n", 5 & 6 ^ 12 | 1);       /* ((5&6)^12)|1 = (4^12)|1 = 8|1 = 9 */
  printf("%d\n", 1 | 2 && 3);          /* (1|2)&&3 = 1 */
  printf("%d\n", 7 > 5 == 1);           /* (7>5)==1 = 1 */
  printf("%d\n", 3 & 1 == 1);           /* 3&(1==1) = 1 */
  /* conditional and assignment */
  int x = 0;
  int y = x ? 1 : 2, z = 3;            /* comma-free: y=2, z=3 */
  printf("%d %d\n", y, z);
  /* unary minus vs binary */
  printf("%d\n", 10 - -5);              /* 15 */
  printf("%d\n", - -3);                 /* 3 */
  return 0;
}

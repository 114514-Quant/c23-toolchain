// FEATURES: lang.expr.bitwise
// ORACLE: any
/* integer promotions: operands are promoted to int before the operation */
#include <stdio.h>
int main(void) {
  unsigned char a = 0xFF, b = 0x01;
  printf("%d\n", a & b);   /* promoted to int: 255 & 1 = 1 */
  printf("%d\n", ~a);      /* ~(int)255 = -256 */
  printf("%u\n", ~0u);     /* ~0u is UINT_MAX */
  printf("%d\n", ~0u == 0);
  unsigned short s = 0xFFFF;
  printf("%d\n", s | 0x10000); /* promoted: 0x1FFFF */
  return 0;
}

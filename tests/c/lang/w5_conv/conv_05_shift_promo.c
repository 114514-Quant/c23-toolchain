// FEATURES: lang.type.promotion
// MODE: run
// ORACLE: any
// 6.5.7: shift operands are promoted; result type is the promoted left operand
#include <stdio.h>
int main(void) {
  unsigned char uc = 0xFF;
  printf("%d\n", uc << 8);
  printf("%zu\n", sizeof(uc << 8));
  printf("%d\n", (unsigned char)(uc << 8));
  printf("%d\n", 1 << 10);
  printf("%zu\n", sizeof(1L << 10));
  return 0;
}

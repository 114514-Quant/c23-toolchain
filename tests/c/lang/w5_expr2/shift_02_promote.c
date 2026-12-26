// FEATURES: lang.expr.shift lang.type.promotion
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* integer promotions: unsigned char and short promote to int */
  unsigned char uc = 0xFF;
  printf("%d\n", uc << 8);
  short sh = 1000;
  printf("%d\n", sh << 4);
  /* result type is the promoted left operand */
  printf("%u\n", 1u << 5);
  long long ll = 1;
  printf("%lld\n", ll << 50);
  /* right shift of positive signed values */
  printf("%d\n", 1000 >> 3);
  /* C23 6.5.7p5: E1 >> E2 is E1 / 2^E2 rounded toward negative infinity */
  printf("%d\n", -8 >> 1);
  printf("%d\n", -7 >> 1);
  printf("%d\n", -1 >> 1);
  return 0;
}

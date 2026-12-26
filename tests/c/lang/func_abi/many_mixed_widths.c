// FEATURES: lang.func.many-args lang.type.promotion lang.type.char-signed lang.expr.call
// ORACLE: any
#include <stdio.h>
static long mix8(char a, short b, int c, long d, unsigned e, long long f, unsigned char g, short h) {
  return a + b * 2 + c * 3 + d * 4 + (long)e * 5 + f * 6 + g * 7 + h * 8;
}
int main(void) {
  printf("%ld\n", mix8(1, 2, 3, 4, 5, 6, 7, 8));
  printf("%ld\n", mix8(-1, -2, -3, -4, 5, -6, 7, -8));
  return 0;
}

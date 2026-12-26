// FEATURES: lang.func.recursion lang.expr.div-mod lang.expr.call lang.expr.cast
// ORACLE: any
#include <stdio.h>
static int digit_sum(long n) { return n == 0 ? 0 : (int)(n % 10) + digit_sum(n / 10); }
static void put_digits(long n) {
  if (n >= 10) put_digits(n / 10);
  putchar((int)('0' + n % 10));
}
int main(void) {
  printf("%d\n", digit_sum(123456789L));
  put_digits(907060);
  putchar('\n');
  return 0;
}

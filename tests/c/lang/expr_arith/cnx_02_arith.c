// FEATURES: lang.expr.const-expr lang.expr.arith
// ORACLE: any
#include <stdio.h>
#define TWO (1 + 1)
enum { N = TWO * 3 };
int main(void) {
  /* constant folding of all operators */
  _Static_assert(2 + 3 * 4 == 14, "prec");
  _Static_assert((2 + 3) * 4 == 20, "paren");
  _Static_assert(17 / 5 == 3 && 17 % 5 == 2, "div");
  _Static_assert(-7 / 2 == -3 && -7 % 2 == -1, "negdiv");
  _Static_assert(1 << 4 == 16, "shift");
  _Static_assert(0xFF & 0x0F == 0x0F, "bitand-prec");  /* == binds tighter than & */
  _Static_assert((0xFF & 0x0F) == 0x0F, "bitand");
  _Static_assert(!0 == 1, "not");
  _Static_assert(sizeof(int) == 4, "sizet");
  _Static_assert(sizeof(int) * 2 == 8, "sizet-arith");
  /* array size from constant expression */
  int a[N];
  printf("%d\n", (int)(sizeof a / sizeof a[0]));
  /* static storage initialized by constant expressions */
  static long t = N * 100L + TWO;
  printf("%ld\n", t);
  return 0;
}

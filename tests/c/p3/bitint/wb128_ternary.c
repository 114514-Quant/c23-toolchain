// FEATURES: lang.type.bitint lang.expr.conditional
// MODE: run
// ORACLE: clang
// _BitInt(128) as conditional operands and result.
#include <stdio.h>
int main(void) {
  _BitInt(128) a = (_BitInt(128))0xdeadbeefcafebabe0123456789abcdefuwb;
  _BitInt(128) b = -a;
  _BitInt(128) m = a > b ? a : b;
  _BitInt(128) n = 1 ? a : b;
  printf("%d %lld\n", (int)(m == a), (long long)(n % 1000000007));
  return 0;
}

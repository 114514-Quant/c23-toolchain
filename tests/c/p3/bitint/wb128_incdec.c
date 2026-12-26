// FEATURES: lang.type.bitint lang.expr.incdec
// MODE: run
// ORACLE: clang
// Pre/post increment and decrement on _BitInt(128).
#include <stdio.h>
int main(void) {
  _BitInt(128) a = (_BitInt(128))0xfffffffffffffffffffffffffffffffeuwb;  /* -2 */
  _BitInt(128) b = a++;
  _BitInt(128) c = ++a;
  _BitInt(128) d = a--;
  _BitInt(128) e = --a;
  printf("%lld %lld %lld %lld %lld\n", (long long)a, (long long)b, (long long)c, (long long)d, (long long)e);
  return 0;
}

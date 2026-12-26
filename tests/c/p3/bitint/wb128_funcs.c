// FEATURES: lang.type.bitint lang.func.prototype-conv lang.func.many-args
// MODE: run
// ORACLE: clang
// _BitInt(128) parameters, return values and recursion.
#include <stdio.h>
typedef _BitInt(128) i128;
static i128 add3(i128 a, i128 b, i128 c) { return a + b + c; }
static i128 fact(int n) { return n <= 1 ? (i128)1 : (i128)n * fact(n - 1); }
static i128 negv(i128 x) { return -x; }
int main(void) {
  i128 s = add3(1, 0x1000000000000000000000000wb, -2);
  i128 f5 = fact(5);
  i128 f20 = fact(20);
  i128 n = negv(0xdeadbeefwb);
  printf("%lld %lld\n", (long long)s, (long long)f5);
  printf("%lld %lld\n", (long long)f20, (long long)n);
  return 0;
}

// p3/bitint_abi/xi_caller_w65: clang-compiled caller drives c23cc callees taking
// wide _BitInt(65)/_BitInt(128) parameters (two INTEGER eightbytes each)
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w65_caller.s
// FEATURES: lang.type.bitint lang.func.prototype-conv lang.func.many-args
#include <stdio.h>
typedef _BitInt(65) b65;
typedef _BitInt(128) b128;
extern long long run65(void);
extern long long run128lo(void);
b65 half65(b65 x) { return x >> 1; }
b65 mix65(b65 a, int n, b65 b) { return a * n + b; }
b128 sq128(b128 x) { return x * x; }
int main(void) {
  long long r65 = run65();
  long long r128 = run128lo();
  int ok = r65 == 4999999999999885LL && r128 == 1000000000000LL;
  printf("%lld %lld %d\n", r65, r128, ok);
  return ok ? 0 : 1;
}

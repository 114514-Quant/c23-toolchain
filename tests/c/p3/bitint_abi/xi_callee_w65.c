// p3/bitint_abi/xi_callee_w65: clang-compiled callee, wide _BitInt(65) params/returns
// (two INTEGER eightbytes: two consecutive GP registers, return in rax:rdx)
// ORACLE: clang compiles this main against the same aux .s.
// FILES: aux/xa_w65_callee.s
// FEATURES: lang.type.bitint lang.func.prototype-conv lang.func.many-args
#include <stdio.h>
typedef _BitInt(65) b65;
extern b65 add65(b65 a, b65 b);
extern b65 mul65(b65 a, b65 b);
extern b65 neg65(b65 a);
extern b65 mix65(b65 a, int n);
int main(void) {
  b65 a = 1000000000000000000wb;
  b65 m = mul65(3037000499wb, 3037000499wb);
  int ok = 1;
  ok &= add65(a, 1wb) == 1000000000000000001wb;
  ok &= add65(a, -a) == 0wb;
  ok &= m == (b65)3037000499wb * 3037000499wb;
  ok &= neg65(a) == -a;
  ok &= neg65(0wb) == 0wb;
  ok &= mix65(a, 1) == a - 1;
  ok &= mix65(-1wb, -2) == 1wb;
  printf("xi_callee_w65 ok=%d\n", ok);
  return ok ? 0 : 1;
}

// FEATURES: lang.expr.div-mod lang.type.bitint
// MODE: run
// ORACLE: none
// Division and remainder on _BitInt(160) (5 limbs), trunc toward zero.
#include <stdio.h>
int main(void) {
  _BitInt(160) a = (_BitInt(160))1000000000000000000wb * 1000000000000000000wb;  /* 10^36 */
  printf("q %lld\n", (long long)(a / 7wb));
  printf("r %lld\n", (long long)(a % 7wb));
  printf("nq %lld\n", (long long)((-a) / 7wb));
  printf("nr %lld\n", (long long)((-a) % 7wb));
  unsigned _BitInt(160) u = (unsigned _BitInt(160))0xffffffffffffffffffffffffffffffffffffffffuwb;
  printf("uq %llu\n", (unsigned long long)(u / 3u));
  printf("ur %llu\n", (unsigned long long)(u % 3u));
  return 0;
}
// env: A = 10 ** 36
// env: U = (1 << 160) - 1
// env: Q = cdiv(A, 7)
// env: R = cmod(A, 7)
// env: NQ = cdiv(-A, 7)
// env: NR = cmod(-A, 7)
// env: UQ = cdiv(U, 3)
// env: UR = cmod(U, 3)
// gen: "q %lld" % d(Q)
// gen: "r %lld" % d(R)
// gen: "nq %lld" % d(NQ)
// gen: "nr %lld" % d(NR)
// gen: "uq %llu" % u(UQ)
// gen: "ur %llu" % u(UR)

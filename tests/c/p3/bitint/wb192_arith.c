// FEATURES: lang.type.bitint lang.expr.arith lang.expr.div-mod
// MODE: run
// ORACLE: none
// _BitInt(192): three full limbs.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(192) a = 0x0123456789abcdef0123456789abcdef0123456789abcdefwb;
  _BitInt(192) b = -1000000000000000000wb;
  _BitInt(192) s = a + b;
  _BitInt(192) m = a * 7;
  _BitInt(192) q = a / 1000000007;
  _BitInt(192) r = a % 1000000007;
  unsigned _BitInt(192) u = 0x0fedcba9876543210fedcba9876543210fedcba987654321uwb;
  unsigned _BitInt(192) us = u + 1;
  pl("a", &a, 3); pl("s", &s, 3); pl("m", &m, 3);
  pl("q", &q, 3); pl("r", &r, 3); pl("us", &us, 3);
  printf("small %lld\n", (long long)(a % 1000));
  return 0;
}
// env: A = 0x0123456789abcdef0123456789abcdef0123456789abcdef
// env: B = -1000000000000000000
// env: U = 0x0fedcba9876543210fedcba9876543210fedcba987654321
// gen: "a" + hexlimbs(A, 3)
// gen: "s" + hexlimbs(A + B, 3)
// gen: "m" + hexlimbs(A * 7, 3)
// gen: "q" + hexlimbs(cdiv(A, 1000000007), 3)
// gen: "r" + hexlimbs(cmod(A, 1000000007), 3)
// gen: "us" + hexlimbs(U + 1, 3)
// gen: "small %lld" % d(cmod(A, 1000))

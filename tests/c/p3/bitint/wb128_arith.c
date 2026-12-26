// FEATURES: lang.type.bitint lang.lex.bitint-suffix lang.expr.arith lang.expr.div-mod
// MODE: run
// ORACLE: clang
// Arithmetic on _BitInt(128): add, sub, mul, div, rem with negative operands.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a = 0x0123456789abcdef0123456789abcdefwb;
  _BitInt(128) b = -1000000000000000000wb;
  _BitInt(128) s = a + b;
  _BitInt(128) d = a - b;
  _BitInt(128) m = a * 3;
  _BitInt(128) q = a / 1000000007;
  _BitInt(128) r = a % 1000000007;
  _BitInt(128) nq = (-a) / 1000000007;
  _BitInt(128) nr = (-a) % 1000000007;
  pl("a", &a, 2); pl("s", &s, 2); pl("d", &d, 2); pl("m", &m, 2);
  pl("q", &q, 2); pl("r", &r, 2); pl("nq", &nq, 2); pl("nr", &nr, 2);
  printf("small %lld %lld\n", (long long)(a % 1000), (long long)(b % 999));
  return 0;
}

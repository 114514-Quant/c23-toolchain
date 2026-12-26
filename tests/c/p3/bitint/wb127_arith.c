// FEATURES: lang.type.bitint lang.lex.bitint-suffix lang.expr.arith
// MODE: run
// ORACLE: clang
// _BitInt(127): odd width, one bit short of the 128-bit ABI size.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(127) a = 0x0123456789abcdef0123456789abcdefwb;
  _BitInt(127) b = -1;
  _BitInt(127) s = a + b;
  _BitInt(127) m = a * 2;
  unsigned _BitInt(127) u = 0xfedcba9876543210fedcba9876543210uwb;
  unsigned _BitInt(127) u2 = u - 1;
  pl("a", &a, 2); pl("s", &s, 2); pl("m", &m, 2);
  pl("u", &u, 2); pl("u2", &u2, 2);
  printf("neg %d %d\n", a < 0, (_BitInt(127))-1 < 0);
  return 0;
}

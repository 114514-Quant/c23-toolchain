// FEATURES: lang.type.bitint lang.expr.arith lang.type.uac
// MODE: run
// ORACLE: clang
// _BitInt(96) arithmetic mixed with int operands (usual arithmetic conversions).
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(96) a = -5000000000wb;
  _BitInt(96) b = 12345678901234567890123wb;
  _BitInt(96) s = a + b;
  _BitInt(96) p = b * 7;
  _BitInt(96) mix = a + 42;
  _BitInt(96) mix2 = 7 * b;
  printf("%lld %lld\n", (long long)s, (long long)mix);
  pl("b", &b, 2); pl("p", &p, 2); pl("mix2", &mix2, 2);
  return 0;
}

// FEATURES: lang.type.bitint lang.expr.compound-assign
// MODE: run
// ORACLE: clang
// Compound assignment operators on _BitInt(128).
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a = 0x11111111111111112222222222222222wb;
  a += 0x33333333333333334444444444444444wb;
  pl("add", &a, 2);
  a -= 1;
  pl("sub", &a, 2);
  a *= 3;
  pl("mul", &a, 2);
  a /= 7;
  pl("div", &a, 2);
  a %= 1000;
  printf("rem %lld\n", (long long)a);
  a = -12345;
  a <<= 65;
  pl("shl", &a, 2);
  a >>= 65;
  printf("shr %lld\n", (long long)a);
  a |= 0xff00wb;
  a &= 0xffffwb;
  a ^= 0x0f0fwb;
  printf("bits %llx\n", (unsigned long long)a);
  return 0;
}

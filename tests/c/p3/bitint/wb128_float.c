// FEATURES: lang.type.bitint lang.type.float-conv
// MODE: run
// ORACLE: clang
// Conversions between _BitInt(128) and floating types (checked via integers only).
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a = 0x00000000000000000000000000123456wb;
  double d = (double)a;
  _BitInt(128) b = (_BitInt(128))d;
  float f = (float)a;
  _BitInt(128) c = (_BitInt(128))f;
  /* 0x123456 = 1193046, exactly representable */
  printf("%d %d\n", (int)(b == a), (int)(c == a));
  _BitInt(128) neg = -a;
  double dn = (double)neg;
  _BitInt(128) back = (_BitInt(128))dn;
  printf("%d %lld\n", (int)(back == neg), (long long)dn);
  return 0;
}

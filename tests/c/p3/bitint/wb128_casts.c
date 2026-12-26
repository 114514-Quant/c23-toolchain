// FEATURES: lang.type.bitint lang.expr.cast lang.type.int-conv
// MODE: run
// ORACLE: clang
// Conversions between _BitInt(128) and narrow types, both directions.
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) big = 0x0123456789abcdef0123456789abcdefwb;
  int i = (int)big;                    /* truncate */
  long long ll = (long long)big;       /* truncate */
  unsigned char uc = (unsigned char)big;
  _BitInt(128) back = (_BitInt(128))i; /* sign-extend */
  _BitInt(128) uback = (_BitInt(128))(unsigned long long)big;
  _BitInt(8) n8 = (_BitInt(8))big;
  _BitInt(128) s8 = (_BitInt(128))n8;
  printf("%d %lld %d\n", i, ll, (int)uc);
  pl("back", &back, 2); pl("uback", &uback, 2); pl("s8", &s8, 2);
  printf("%d %d\n", (int)n8, (int)(s8 == -33));
  return 0;
}

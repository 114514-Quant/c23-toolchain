// FEATURES: lang.type.bitint lang.expr.shift
// MODE: run
// ORACLE: clang
// Shifts on _BitInt(128): multi-limb carries, counts crossing limb boundaries.
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  unsigned _BitInt(128) one = 1;
  unsigned _BitInt(128) big = one << 100;
  unsigned _BitInt(128) back = big >> 100;
  unsigned _BitInt(128) top = one << 127;
  unsigned _BitInt(128) u = 0x123456789abcdef0fedcba9876543210uwb;
  unsigned _BitInt(128) hi = u >> 64;      /* the high limb */
  _BitInt(128) neg = -5;
  _BitInt(128) nr = neg >> 120;            /* arithmetic shift of a negative */
  printf("%d %d\n", (int)(back == one), (int)(hi == 0x123456789abcdef0uwb));
  printf("%llx\n", (unsigned long long)nr);
  pl("top", &top, 2); pl("hi", &hi, 2); pl("nr", &nr, 2);
  return 0;
}

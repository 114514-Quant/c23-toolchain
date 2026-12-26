// FEATURES: lang.expr.shift lang.type.bitint
// MODE: run
// ORACLE: none
// Shifts on _BitInt(192) crossing limb boundaries (64, 100, 128, 190).
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  unsigned _BitInt(192) u = 0x0123456789abcdef0123456789abcdef0123456789abcdefuwb;
  unsigned _BitInt(192) s64 = u << 64;
  unsigned _BitInt(192) s100 = u << 100;
  unsigned _BitInt(192) r50 = u >> 50;
  unsigned _BitInt(192) r130 = u >> 130;
  _BitInt(192) one = 1;
  _BitInt(192) big = one << 190;
  pl("s64", &s64, 3); pl("s100", &s100, 3);
  pl("r50", &r50, 3); pl("r130", &r130, 3);
  pl("big", &big, 3);
  printf("neg %d\n", big < 0);
  return 0;
}
// env: A = 0x0123456789abcdef0123456789abcdef0123456789abcdef
// gen: "s64" + hexlimbs((A << 64) % (1 << 192), 3)
// gen: "s100" + hexlimbs((A << 100) % (1 << 192), 3)
// gen: "r50" + hexlimbs(A >> 50, 3)
// gen: "r130" + hexlimbs(A >> 130, 3)
// gen: "big" + hexlimbs(1 << 190, 3)
// gen: "neg %d" % (1 if (1 << 190) >= (1 << 191) else 0)

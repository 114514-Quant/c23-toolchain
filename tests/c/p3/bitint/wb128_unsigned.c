// FEATURES: lang.type.bitint lang.type.unsigned-wrap lang.expr.arith
// MODE: run
// ORACLE: clang
// unsigned _BitInt(128): wraparound, division and remainder.
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  unsigned _BitInt(128) m = (unsigned _BitInt(128))1 << 127;
  unsigned _BitInt(128) big = m - 1;
  unsigned _BitInt(128) w = big + 3;              // wraps to 2
  unsigned _BitInt(128) q = big / 1000000007u;
  unsigned _BitInt(128) r = big % 1000000007u;
  pl("m", &m, 2); pl("big", &big, 2); pl("w", &w, 2); pl("q", &q, 2); pl("r", &r, 2);
  printf("fits %llu %llu\n", (unsigned long long)(big % 1000), (unsigned long long)w);
  return 0;
}

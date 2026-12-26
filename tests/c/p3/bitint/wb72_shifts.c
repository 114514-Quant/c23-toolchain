// FEATURES: lang.type.bitint lang.expr.shift
// MODE: run
// ORACLE: clang
// Shifts on unsigned _BitInt(72), including counts of 64 and more and variable counts.
#include <stdio.h>
int main(void) {
  unsigned _BitInt(72) a = 0xdeadbeef12345678uwb;
  unsigned _BitInt(72) l = a << 40;
  unsigned _BitInt(72) l64 = a << 64;
  unsigned _BitInt(72) r = a >> 40;
  int k = 33;
  unsigned _BitInt(72) lv = a << k;
  unsigned _BitInt(72) back = l64 >> 64;
  printf("%llx %llx\n", (unsigned long long)l, (unsigned long long)r);
  printf("%llx %llx %llx\n", (unsigned long long)l64, (unsigned long long)lv, (unsigned long long)back);
  return 0;
}

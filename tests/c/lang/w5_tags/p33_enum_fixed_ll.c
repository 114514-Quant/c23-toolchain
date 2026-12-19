// FEATURES: lang.type.enum-fixed
// ORACLE: any
#include <stdio.h>

enum Big : long long { MIN = -1LL << 40, MAX = 1LL << 40 };

int main(void) {
  _Static_assert(sizeof(enum Big) == 8, "size");
  printf("%lld %lld %d\n", (long long)MIN, (long long)MAX, (int)sizeof(enum Big));
  return 0;
}

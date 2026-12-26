// FEATURES: lang.atomic.builtins
// MODE: run
// _Atomic long long arithmetic.
#include <stdio.h>
int main(void) {
  _Atomic long long v = 1000000000000LL;
  v += 1;
  v++;
  printf("%lld\n", v);
  _Atomic long l = -5;
  l--;
  printf("%ld\n", l);
  return 0;
}

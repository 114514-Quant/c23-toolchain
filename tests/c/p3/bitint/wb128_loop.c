// FEATURES: lang.stmt.while lang.stmt.for lang.type.bitint
// MODE: run
// ORACLE: clang
// _BitInt(128) as a loop counter and accumulator (factorial 30).
#include <stdio.h>
int main(void) {
  _BitInt(128) f = 1;
  for (_BitInt(128) i = 1; i <= 30; i++) f *= i;
  printf("f30 %016llx %016llx\n", (unsigned long long)f, (unsigned long long)(f >> 64));
  _BitInt(128) s = 0;
  int n = 0;
  for (_BitInt(128) i = 1; s < 1000000000000wb; i *= 3) { s += i; n++; }
  printf("s %lld n %d\n", (long long)s, n);
  return 0;
}

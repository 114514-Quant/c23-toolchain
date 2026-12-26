// FEATURES: lang.type.bitint
// MODE: run
// ORACLE: none
// _BitInt(1000): 16 limbs; big shifts and arithmetic.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  unsigned _BitInt(1000) u = 1;
  u <<= 999;                 /* 2^999 */
  pl("u", &u, 16);
  unsigned _BitInt(1000) v = u - 1;   /* 2^999-1: low limbs all ones */
  pl("v", &v, 16);
  _BitInt(1000) s = (_BitInt(1000))u / 3;
  printf("q %llu\n", (unsigned long long)s);
  printf("sz %zu al %zu\n", sizeof(u), _Alignof(unsigned _BitInt(1000)));
  return 0;
}
// env: U = 1 << 999
// env: V = U - 1
// env: SW = U - (1 << 1000)
// env: Q = cdiv(SW, 3)
// gen: "u" + hexlimbs(U, 16)
// gen: "v" + hexlimbs(V, 16)
// gen: "q %llu" % u(Q)
// gen: "sz %zu al %zu" % (128, 8)

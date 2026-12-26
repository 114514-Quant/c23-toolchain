// FEATURES: lang.type.bitint
// MODE: run
// ORACLE: none
// _BitInt(65535): the maximum width (1024 limbs, 8192 bytes).
#include <stdio.h>
typedef unsigned long long ull;
int main(void) {
  unsigned _BitInt(65535) u = 1;
  u <<= 65534;               /* the very top bit */
  printf("sz %zu al %zu\n", sizeof(u), _Alignof(unsigned _BitInt(65535)));
  printf("top %llu\n", (unsigned long long)(u >> 65472));   /* top limb */
  unsigned _BitInt(65535) v = u - 1;   /* 2^65534-1 */
  printf("lo %llu\n", (unsigned long long)v);
  printf("hi %llu\n", (unsigned long long)(v >> 65472));
  _BitInt(65535) s = -1;
  printf("neg %d\n", s < 0);
  printf("slo %llu\n", (unsigned long long)s);
  return 0;
}
// env: U = 1 << 65534
// env: V = U - 1
// gen: "sz %zu al %zu" % (8192, 8)
// gen: "top %llu" % u(U >> 65472)
// gen: "lo %llu" % u(V)
// gen: "hi %llu" % u(V >> 65472)
// gen: "neg %d" % 1
// gen: "slo %llu" % u(-1)

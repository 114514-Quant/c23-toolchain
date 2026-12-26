// FEATURES: lang.type.bitint
// MODE: run
// ORACLE: none
// _BitInt(4096): 64 limbs; wide shifts, bit ops and division.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  unsigned _BitInt(4096) u = 1;
  u <<= 4095;                /* 2^4095 */
  pl("u", &u, 64);
  unsigned _BitInt(4096) v = u - 1;
  pl("v", &v, 64);
  unsigned _BitInt(4096) w = (u >> 2000) | 1;
  pl("w", &w, 64);
  _BitInt(4096) s = -1;
  _BitInt(4096) q = s / 1000000007;
  printf("q %llu\n", (unsigned long long)q);
  printf("sz %zu\n", sizeof(u));
  return 0;
}
// env: U = 1 << 4095
// env: V = U - 1
// env: W = (U >> 2000) | 1
// env: Q = cdiv(-1, 1000000007)
// env: U4096 = U
// gen: "u" + hexlimbs(U, 64)
// gen: "v" + hexlimbs(V, 64)
// gen: "w" + hexlimbs(W, 64)
// gen: "q %llu" % d(Q)
// gen: "sz %zu" % 512

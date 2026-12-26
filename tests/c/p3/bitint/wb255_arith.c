// FEATURES: lang.type.bitint lang.expr.arith
// MODE: run
// ORACLE: none
// _BitInt(255): odd width, 4 limbs with a partial top limb.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(255) a = 1;
  a <<= 253;           /* 2^253 */
  a -= 1;              /* 2^253-1 */
  _BitInt(255) b = -3;
  _BitInt(255) s = a + b;
  _BitInt(255) m = a / 5;
  unsigned _BitInt(255) u = 1;
  u <<= 254;           /* 2^254, the max power of two */
  unsigned _BitInt(255) u2 = u - 1;    /* 2^254-1: all bits set */
  unsigned _BitInt(255) u3 = u + u;    /* wraps to 0 */
  pl("a", &a, 4); pl("s", &s, 4); pl("m", &m, 4);
  pl("u2", &u2, 4); pl("u3", &u3, 4);
  printf("cmp %d\n", a > b);
  return 0;
}
// env: A = (1 << 253) - 1
// env: M = cdiv(A, 5)
// env: U2 = (1 << 254) - 1
// gen: "a" + hexlimbs(A, 4)
// gen: "s" + hexlimbs(A - 3, 4)
// gen: "m" + hexlimbs(M, 4)
// gen: "u2" + hexlimbs(U2, 4)
// gen: "u3" + hexlimbs(0, 4)
// gen: "cmp %d" % (1 if A > -3 else 0)

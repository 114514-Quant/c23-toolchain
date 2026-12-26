// FEATURES: lang.type.bitint
// MODE: run
// ORACLE: none
// _BitInt(256): four full limbs; add/sub/mul and bit operations.
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(256) a = 0x0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefwb;
  _BitInt(256) b = -0x0000000000000001000000000000000000000000000000000000000000000000wb;
  _BitInt(256) s = a + b;
  _BitInt(256) x = a ^ b;
  _BitInt(256) o = a | b;
  _BitInt(256) n = ~a;
  unsigned _BitInt(256) u = 0xffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffuwb;
  unsigned _BitInt(256) us = u + 1u;   /* wraps to 0 */
  pl("a", &a, 4); pl("s", &s, 4); pl("x", &x, 4);
  pl("o", &o, 4); pl("n", &n, 4); pl("us", &us, 4);
  printf("eq %d\n", (a ^ b) == s);
  return 0;
}
// env: A = 0x0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef
// env: B = -(1 << 192)
// env: U = (1 << 256) - 1
// gen: "a" + hexlimbs(A, 4)
// gen: "s" + hexlimbs(A + B, 4)
// gen: "x" + hexlimbs(A ^ B, 4)
// gen: "o" + hexlimbs(A | B, 4)
// gen: "n" + hexlimbs(~A, 4)
// gen: "us" + hexlimbs(U + 1, 4)
// gen: "eq %d" % (1 if (A ^ B) == A + B else 0)

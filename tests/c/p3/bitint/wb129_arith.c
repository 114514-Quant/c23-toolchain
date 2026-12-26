// FEATURES: lang.type.bitint lang.lex.bitint-suffix lang.expr.arith
// MODE: run
// ORACLE: none
// _BitInt(129): one limb past the 128-bit ABI size (3 limbs).
#include <stdio.h>
typedef unsigned long long ull;
static void pl(const char *tag, const void *p, int n) {
  const ull *l = (const ull *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(129) a = 0x0123456789abcdef0123456789abcdef01234567wb;
  _BitInt(129) b = -0x1fwb;
  _BitInt(129) s = a + b;
  _BitInt(129) m = a * 3;
  pl("a", &a, 3); pl("s", &s, 3); pl("m", &m, 3);
  printf("neg %d\n", a < 0);
  return 0;
}
// env: A = 0x0123456789abcdef0123456789abcdef01234567 % (1 << 129)
// env: A = A - (1 << 129) if A >> 128 else A
// env: B = -0x1f
// gen: "a" + hexlimbs(A, 3)
// gen: "s" + hexlimbs(A + B, 3)
// gen: "m" + hexlimbs(((A * 3) + (1 << 128)) % (1 << 129) - (1 << 128), 3)
// gen: "neg %d" % (1 if A < 0 else 0)

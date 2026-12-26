// FEATURES: lang.type.bitint lang.expr.bitwise
// MODE: run
// ORACLE: clang
// Bitwise operators, ~ and unary - on _BitInt(128).
#include <stdio.h>
static void pl(const char *tag, const void *p, int n) {
  const unsigned long long *l = (const unsigned long long *)p;
  printf("%s", tag);
  for (int i = 0; i < n; i++) printf(" %016llx", (unsigned long long)l[i]);
  printf("\n");
}
int main(void) {
  _BitInt(128) a = 0x0f0f0f0f0f0f0f0f1a2b3c4d5e6f7e8dwb;
  _BitInt(128) b = 0x00ff00ff00ff00ff00ff00ff00ff00ffwb;
  _BitInt(128) x = a & b;
  _BitInt(128) o = a | b;
  _BitInt(128) xr = a ^ b;
  _BitInt(128) n = ~a;
  _BitInt(128) g = -a;
  pl("x", &x, 2); pl("o", &o, 2); pl("xr", &xr, 2); pl("n", &n, 2); pl("g", &g, 2);
  printf("%d %d\n", (int)(n == g + 1), (int)(~n == a));
  return 0;
}

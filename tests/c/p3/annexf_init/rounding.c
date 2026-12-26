// FEATURES: lang.type.float-arith lang.expr.const-expr
// ORACLE: any
// MODE: run
// C23 6.7.9p13 + Annex F.8.2/F.8.5: translation-time floating-point
// evaluation of static initializers (round-to-nearest, no exceptions).
#include <stdio.h>
#include <string.h>
static void p64(const char *t, double v) {
  unsigned long long b; memcpy(&b, &v, 8); printf("%s %016llx\n", t, b);
}
static void p32(const char *t, float v) {
  unsigned b; memcpy(&b, &v, 4); printf("%s %08x\n", t, b);
}
static void p80(const char *t, long double v) {
  unsigned char b[16]; memset(b, 0, 16); memcpy(b, &v, 16);
  printf("%s ", t);
  for (int i = 9; i >= 0; i--) printf("%02x", b[i]);
  printf("\n");
}
static double a = 1.0 + 0x1.8p-52;
static double b = 0.5 + 0x1p-54;
static double c = 0x1.fffffffffffffp-1 + 0x1p-54;
static float d = 1.0f + 0x1.8p-24f;
static float e = 0.5f + 0x1p-26f;
static double f = 1.0 / 3.0;
static double g = 2.0 / 3.0;
static double h = 0.1 + 0.2;
static float i = 0.1f + 0.2f;

int main(void) {
  p64("a", a);
  p64("b", b);
  p64("c", c);
  p32("d", d);
  p32("e", e);
  p64("f", f);
  p64("g", g);
  p64("h", h);
  p32("i", i);

  return 0;
}

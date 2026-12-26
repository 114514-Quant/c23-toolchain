// FEATURES: lang.type.nan-inf lang.type.float-arith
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
static double z1 = -0.0;
static double z2 = 0.0 * -1.0;
static double z3 = 0.0 - 0.0;
static double z4 = -0.0 + -0.0;
static double z5 = 0.0 + -0.0;
static double z6 = -0.0 + 0.0;
static double z7 = -0.0 - 0.0;
static double z8 = -1e-320 / 1e10;
static float zf = 0.0f * -1.0f;
static long double zl = -0.0L;

int main(void) {
  p64("z1", z1);
  p64("z2", z2);
  p64("z3", z3);
  p64("z4", z4);
  p64("z5", z5);
  p64("z6", z6);
  p64("z7", z7);
  p64("z8", z8);
  p32("zf", zf);
  p80("zl", zl);

  return 0;
}

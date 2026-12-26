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
static double d1 = 0.0 / 0.0;
static double d2 = -(0.0 / 0.0);
static float f1 = 0.0f / 0.0f;
static long double l1 = 0.0L / 0.0L;
static double a[2] = { 0.0 / 0.0, 0.0f / 0.0f };

int main(void) {
  p64("d1", d1);
  p64("d2", d2);
  p32("f1", f1);
  p80("l1", l1);
  p64("a0", a[0]);
  p32("a1", a[1]);

  return 0;
}

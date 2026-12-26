// FEATURES: lang.type.float-arith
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
static double u1 = 1e-320;
static double u2 = 0x1p-1074;
static double u3 = 1e-320 / 1e10;
static double u4 = 1e-320 * 1e-320;
static double u5 = 1e-320 + -1e-320;
static float uf = 1e-46f;
static long double ul = 1e-4951L;
static long double ul2 = 0x1p-16445L;

int main(void) {
  p64("u1", u1);
  p64("u2", u2);
  p64("u3", u3);
  p64("u4", u4);
  p64("u5", u5);
  p32("uf", uf);
  p80("ul", ul);
  p80("ul2", ul2);

  return 0;
}

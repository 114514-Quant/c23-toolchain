// FEATURES: lang.type.nan-inf lang.type.float-arith
// ORACLE: any
// MODE: run
// C23 6.7.9p13 + Annex F.8.2/F.8.5: translation-time floating-point
// evaluation of static initializers (round-to-nearest, no exceptions).
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <float.h>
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
static double p = 1.0 / 0.0;
static double n = -1.0 / 0.0;
static double ov1 = 1e308 * 10.0;
static double ov2 = 1e308 + 1e308;
static double ov3 = 1e308 / 1e-308;
static double ov4 = -(1e308 * 10.0);
static float pf = 1.0f / 0.0f;
static long double pl = 1.0L / 0.0L;
static long double hvl = __builtin_huge_vall();
static double hv = __builtin_huge_val();
static double infm = INFINITY;

int main(void) {
  p64("p", p);
  p64("n", n);
  p64("ov1", ov1);
  p64("ov2", ov2);
  p64("ov3", ov3);
  p64("ov4", ov4);
  p32("pf", pf);
  p80("pl", pl);
  p80("hvl", hvl);
  p64("hv", hv);
  p64("infm", infm);

  return 0;
}

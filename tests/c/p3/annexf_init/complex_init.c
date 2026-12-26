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
static double _Complex z1 = 0.0 / 0.0 + 1.0i;
static double _Complex z2 = 1.0 / 0.0 - 2.0i;
static double _Complex z3 = -0.0 + 0.0i;

int main(void) {
  p64("z1r", __real__ z1);
  p64("z1i", __imag__ z1);
  p64("z2r", __real__ z2);
  p64("z2i", __imag__ z2);
  p64("z3r", __real__ z3);
  p64("z3i", __imag__ z3);

  return 0;
}

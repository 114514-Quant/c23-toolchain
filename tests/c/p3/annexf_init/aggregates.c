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
struct S { float f; double d; long double l; };
static struct S s = { 1.0f / 0.0f, 0.0 / 0.0, -1.0L / 0.0L };
static double arr[4] = { 0.0 / 0.0, 1.0 / 0.0, -0.0, 1e308 * 10.0 };
static double m[2][2] = { { 1.0 / 0.0, 0.0 / 0.0 }, { -0.0, 1e-320 / 1e10 } };

int main(void) {
  p32("s_f", s.f);
  p64("s_d", s.d);
  p80("s_l", s.l);
  p64("arr0", arr[0]);
  p64("arr1", arr[1]);
  p64("arr2", arr[2]);
  p64("arr3", arr[3]);
  p64("m00", m[0][0]);
  p64("m01", m[0][1]);
  p64("m10", m[1][0]);
  p64("m11", m[1][1]);

  return 0;
}

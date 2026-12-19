// FEATURES: lang.func.float-args lang.type.float-arith lang.expr.call
// ORACLE: any
#include <stdio.h>
static float fscale(float a, float b, float c, float d) { return (a + b) * c - d; }
static float fsum6(float a, float b, float c, float d, float e, float f) {
  return a + b * 2 + c * 3 + d * 4 + e * 5 + f * 6;
}
int main(void) {
  float r = fscale(1.5f, 2.5f, 4.0f, 1.0f);
  float s = fsum6(1, 2, 3, 4, 5, 6);
  printf("%d %d %d %d\n", (int)r, r == 15.0f, (int)s, s == 91.0f);
  return 0;
}

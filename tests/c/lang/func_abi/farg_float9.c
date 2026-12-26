// FEATURES: lang.func.float-args lang.func.many-args lang.type.float-arith
// ORACLE: any
#include <stdio.h>
static float fsum9(float a1, float a2, float a3, float a4, float a5,
                    float a6, float a7, float a8, float a9) {
  return a1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 + a7 * 7 + a8 * 8 + a9 * 9;
}
int main(void) {
  float r1 = fsum9(1, 2, 3, 4, 5, 6, 7, 8, 9);
  float r2 = fsum9(9, 8, 7, 6, 5, 4, 3, 2, 1);
  printf("%d %d %d %d\n", (int)r1, r1 == 285.0f, (int)r2, r2 == 165.0f);
  return 0;
}

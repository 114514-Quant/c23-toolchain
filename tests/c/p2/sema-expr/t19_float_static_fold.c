// FEATURES: lang.type.float-arith lang.expr.const-expr
// float static initializers fold constant arithmetic exactly
#include <stdio.h>
static double a = 1.0 / 4.0;
static double b = 0.5 + 0.25;
static float c = 3 * 0.5f;
static double d = 250.0;
static double e = -0.0;
static float f = 1.0f / 8.0f;
int main(void) {
  if (a != 0.25) return 1;
  if (b != 0.75) return 2;
  if (c != 1.5f) return 3;
  if (d != 250.0) return 4;
  if (e != 0.0 || e > 0.0) return 5;   /* negative zero */
  if (f != 0.125f) return 6;
  if (1.0 / a != 4.0) return 7;
  printf("ok\n");
  return 0;
}

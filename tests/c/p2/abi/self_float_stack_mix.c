// p2/abi/self_float_stack_mix: floats, doubles and ints interleaved past the registers
// FEATURES: lang.func.float-args lang.func.many-args
#include <stdio.h>
static double mix9(float f1, float f2, float f3, float f4, float f5,
                   float f6, float f7, float f8, float f9,
                   double d1, double d2, double d3, double d4, double d5,
                   double d6, double d7, double d8, double d9) {
  return f1 + 2*f2 + 3*f3 + 4*f4 + 5*f5 + 6*f6 + 7*f7 + 8*f8 + 9*f9
       + d1 + 2*d2 + 3*d3 + 4*d4 + 5*d5 + 6*d6 + 7*d7 + 8*d8 + 9*d9;
}
int main(void) {
  double r = mix9(1, 2, 3, 4, 5, 6, 7, 8, 9, 1, 2, 3, 4, 5, 6, 7, 8, 9);
  printf("%d %d\n", (int)r, r == 570.0);
  return 0;
}

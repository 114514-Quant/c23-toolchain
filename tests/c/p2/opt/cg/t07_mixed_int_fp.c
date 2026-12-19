// t07_mixed_int_fp: integer and floating-point operands mixed in one expression tree —
// int<->double and int<->float conversions interleaved with integer arithmetic; results
// are printed through integer casts and comparisons only.
#include <stdio.h>
// FEATURES: lang.type.float-arith lang.type.float-conv lang.type.double-arith lang.type.int-conv
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
int main(void) {
  double d = 2.5;
  float f = 1.25f;
  int i = 7;
  long l = 1000000L;
  unsigned u = 4000000000u;
  double r1 = d * i + f;
  double r2 = d / 4 + i / 2;
  float r3 = (float)(d / 8) + f;
  int r4 = (int)(d * 8) - i;
  long r5 = (long)(d * 1000000.0);
  double r6 = (double)u / 4.0;
  long r7 = (long)r6 + l;
  int r8 = (int)f + (int)(f * 2.0f);
  double r9 = i / 2 * d;
  printf("%d %d %d %d\n", (int)r1, (int)(r2 * 100), (int)(r3 * 1000), r4);
  printf("%ld %ld %ld %d %d\n", r5, (long)r6, r7, r8, (int)r9);
  printf("%d %d %d\n", r1 > 18.0, r2 < 3.7, r3 == 1.5625f);
  return 0;
}

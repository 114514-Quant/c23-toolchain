// t09_live_across_call: values of every register class stay live across calls — the
// callee takes eight arguments and clobbers every caller-saved register, so the caller
// must save the pre-call values itself.
#include <stdio.h>
// FEATURES: lang.func.many-args lang.func.float-args lang.opt.o2 lang.expr.arith
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
static long sink8(long a, long b, long c, long d, long e, long f, long g, long h) {
  return a * 1 + b * 2 + c * 3 + d * 4 + e * 5 + f * 6 + g * 7 + h * 8;
}
static double dsink4(double a, double b, double c, double d) {
  return a + b * 2.0 + c * 3.0 + d * 4.0;
}
static volatile unsigned g_s = 5u;
int main(void) {
  unsigned long k0 = 0x0f0f0f0f0f0f0f0fuLL, k1 = 0x0123456789abcdefuLL, k2 = 0x0000deadbeefcafeuLL;
  int ki = 17;
  double kd = 2.5;
  long r1 = sink8((long)k0, (long)k1, (long)k2, ki, ki + 1, (long)g_s, 9L, 10L);
  double r2 = dsink4(kd, kd * 2.0, 1.5, 0.25);
  unsigned v = g_s;
  unsigned long use = (k0 ^ k1) + k2 * 3u + (unsigned long)(ki * 2) + (unsigned long)r1
                    + (unsigned long)(long)(r2 * 16.0) + v;
  printf("%lu %ld %ld\n", use, r1, (long)(r2 * 16.0));
  return 0;
}

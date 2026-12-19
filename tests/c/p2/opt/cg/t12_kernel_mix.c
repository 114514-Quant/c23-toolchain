// t12_kernel_mix: a small numeric kernel combining register pressure, variable shifts,
// division, floating point, a many-argument call and a by-value struct in one loop nest.
#include <stdio.h>
// FEATURES: lang.prog.numeric lang.opt.o2 lang.opt.loop lang.expr.arith lang.func.struct-arg
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
struct V { unsigned long a; double d; };
static double blend(struct V v, long k, double w) {
  return v.d * w + (double)(v.a & 0xffuL) + (double)k * 0.5;
}
static double pick(double a, double b, double c, double d, double e, double f) {
  return a * 0.5 + b * 0.25 + c * 0.125 + d * 0.0625 + e * 0.03125 + f * 0.015625;
}
int main(void) {
  unsigned long h = 0xcbf29ce484222325uLL;
  unsigned long acc = 0;
  double dacc = 0.0;
  for (int i = 0; i < 24; i++) {
    unsigned long x = h ^ (unsigned long)i * 0x9e3779b97f4a7c15uLL;
    unsigned long r = (x >> 13) | (x << 51);
    unsigned long q = x / 11uL + 1uL, m = x % 11uL;
    struct V v;
    v.a = r;
    v.d = (double)(int)(r & 0xffuL) / 4.0;
    double b = blend(v, (long)(m & 0x7uL), 2.0);
    double p = pick(v.d, b, (double)q, (double)m, (double)(int)(x & 0xfuL), 1.0);
    dacc = dacc * 1.25 + b + p;
    if (dacc > 1.0e15) dacc = 1.0e15;
    acc = acc * 31uL + (r & 0xffffuL) + q + m;
    h = h * 0x100000001b3uLL ^ (unsigned long)(int)b;
  }
  printf("%lu %ld\n", acc, (long)(dacc * 256.0));
  return 0;
}

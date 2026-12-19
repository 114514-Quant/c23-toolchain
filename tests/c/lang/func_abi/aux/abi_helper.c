#include "abi_helper.h"
long aux_sum10(long a, long b, long c, long d, long e,
               long f, long g, long h, long i, long j) {
  return a + b + c + d + e + f + g + h + i + j;
}
R2 aux_mk(int a, int b) {
  R2 r = {a, b};
  return r;
}
int aux_apply(R2 r, int k) { return (r.a + r.b) * k; }

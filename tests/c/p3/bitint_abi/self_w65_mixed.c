// self_w65_mixed: mixed GPR/XMM/stack placement with wide _BitInt arguments -
// doubles consume XMM registers, ints consume GPRs, wide _BitInt args need GP pairs
// and spill whole to the stack when the pair does not fit
// ORACLE: clang
// FEATURES: lang.type.bitint lang.func.float-args lang.func.many-args
#include <stdio.h>
typedef _BitInt(65) b65;
typedef _BitInt(128) b128;
static b65 m65(double d, int i1, b65 w, double d2, int i2, int i3, int i4, int i5) {
  /* d:xmm0 i1:rdi w:rsi,rdx d2:xmm1 i2:rcx i3:r8 i4:r9 i5:stack */
  return w + (b65)(long long)d + i1 + i2 + i3 + i4 + i5 + (b65)(long long)d2;
}
static b128 m128(int i1, double d1, b128 w, int i2, double d2, int i3, int i4,
                 int i5, int i6, int i7) {
  /* i1:rdi d1:xmm0 w:rsi,rdx i2:rcx d2:xmm1 i3:r8 i4:r9 i5..i7:stack */
  return w + (b128)(long long)d1 + (b128)(long long)d2 + i1 + i2 + i3 + i4 + i5 + i6 + i7;
}
int main(void) {
  b65 r1 = m65(1.5, 10, (_BitInt(65))1000000000000000wb, 2.25, 20, 30, 40, 50);
  b128 r2 = m128(1, 100.5, (_BitInt(128))100000000000000000wb, 2, 200.25, 3, 4, 5, 6, 7);
  int ok = r1 == (b65)1000000000000153wb;
  ok &= r2 == (b128)100000000000000328wb;
  printf("%d %d\n", (int)(r1 == (b65)1000000000000153wb), (int)ok);
  return ok ? 0 : 1;
}

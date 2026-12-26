// t04_divmod_pairs: signed and unsigned division/modulo pairs; each div keeps the
// quotient in %rax and the remainder in %rdx, so several live div results force
// fixed-register moves between divisions.
#include <stdio.h>
// FEATURES: lang.expr.div-mod lang.expr.arith lang.type.int-conv lang.opt.o2
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
int main(void) {
  long a = 1000000007L, b = 998244353L;
  long q1 = a / b, r1 = a % b;
  long c = 123456789L, d = 9876L;
  long q2 = c / d, r2 = c % d;
  long e = -123456789L, f = 9876L;
  long q3 = e / f, r3 = e % f;
  unsigned long ua = 0xf0f0f0f0f0f0f0f0uLL, ub = 0x1234567uLL;
  unsigned long uq1 = ua / ub, ur1 = ua % ub;
  unsigned uc = 0xdeadbeefu, ud = 0x3cu;
  unsigned uq2 = uc / ud, ur2 = uc % ud;
  long mix = q1 * 2L + r1 * 3L + q2 * 5L + r2 * 7L + q3 * 11L + r3 * 13L
           + (long)(uq1 & 0xffffuL) * 17L + (long)(ur1 & 0xffuL) * 29L
           + (long)uq2 * 31L + (long)ur2 * 37L;
  printf("%ld %ld %ld %ld %ld\n", q1, r1, q3, r3, mix);
  printf("%lu %lu %u %u\n", uq1, ur1, uq2, ur2);
  return 0;
}

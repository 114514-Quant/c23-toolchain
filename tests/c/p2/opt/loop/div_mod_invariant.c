// p2/opt/loop/div_mod_invariant: division and modulo with an invariant divisor
// inside a loop — signed division truncates toward zero and % takes the sign of
// the dividend for every iteration, hoisted or not.
// FEATURES: lang.expr.div-mod lang.stmt.for lang.opt.loop lang.expr.arith
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long sum_mod(int n, long d) {
  long s = 0;
  for (int i = 1; i <= n; i++)
    s += i % d; /* d invariant, always nonzero here */
  return s;
}

static long sum_negdiv(int n, long d) {
  long s = 0;
  for (int i = 1; i <= n; i++)
    s += (-i) / d + (-i) % d; /* truncation toward zero, sign of dividend */
  return s;
}

int main(void) {
  long r1 = sum_mod(6, 4);   /* 1+2+3+0+1+2 */
  long r2 = sum_mod(0, 4);
  long r3 = sum_negdiv(5, 3); /* -1/3+(-1%3) + ... per i */
  long r4 = sum_negdiv(3, 2); /* -1/2=-0? -1/2=0, -1%2=-1; -2/2=-1, -2%2=0; -3/2=-1, -3%2=-1 */
  printf("%ld %ld %ld %ld\n", r1, r2, r3, r4);
  return 0;
}

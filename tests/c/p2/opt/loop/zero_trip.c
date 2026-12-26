// p2/opt/loop/zero_trip: a loop that may execute zero times must not have its
// body's effects or traps moved before the loop: a division by a variable that
// is zero when the trip count is zero must never execute, and a side-effecting
// call must not run.
// FEATURES: lang.opt.loop lang.stmt.for lang.stmt.while lang.expr.div-mod lang.expr.call
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long zero_div(int n, long x, long d) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += x / d; /* when n == 0 this never executes, even with d == 0 */
  return s;
}

static long zero_mod(int n, long x, long d) {
  long s = 0;
  int i = 0;
  while (i < n) { /* while form, zero trip when n == 0 */
    s += x % d;
    i++;
  }
  return s;
}

static int runs;
static int effect(void) { runs++; return 3; }

static long zero_call(int n) {
  long s = 0;
  for (int i = 0; i < n; i++)
    s += effect();
  return s * 100 + runs;
}

int main(void) {
  long r1 = zero_div(0, 5, 0); /* d == 0, loop never runs: no trap */
  long r2 = zero_div(4, 9, 2);
  long r3 = zero_div(3, -7, 2);
  long r4 = zero_mod(0, 5, 0);
  long r5 = zero_mod(2, 7, 4);
  long r6 = zero_call(0);
  long r7 = zero_call(2);
  printf("%ld %ld %ld %ld %ld %ld %ld\n", r1, r2, r3, r4, r5, r6, r7);
  return 0;
}

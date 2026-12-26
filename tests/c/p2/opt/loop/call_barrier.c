// p2/opt/loop/call_barrier: a call between two evaluations of an expression
// over globals is a barrier: the second evaluation must observe the new value,
// and a call inside a loop body must run once per executed iteration (never be
// hoisted or duplicated).
// FEATURES: lang.opt.o2 lang.opt.ssa lang.stmt.for lang.expr.call lang.decl.storage-static
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static int g = 1;
static int calls;

static int bump(int d) {
  g += d;
  return g;
}

static int inv(void) {
  calls++;
  return 5;
}

static int around_call(int d) {
  int a = g * 10;
  int m = bump(d); /* changes g */
  int b = g * 10;  /* must not be folded with a */
  return a + m + b;
}

static int per_iter(int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += inv() + i; /* inv() once per executed iteration */
  return s * 100 + calls;
}

int main(void) {
  int r1 = around_call(3); /* g: 1 -> 4 */
  int r2 = around_call(-2); /* g: 4 -> 2 */
  int r3 = per_iter(3);
  int r4 = per_iter(0);
  printf("%d %d %d %d\n", r1, r2, r3, r4);
  return 0;
}

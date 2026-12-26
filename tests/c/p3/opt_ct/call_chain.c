// FEATURES: lang.opt.ssa lang.opt.inline lang.expr.call lang.expr.conditional
// ORACLE: any
#include <stdio.h>
/* call/ternary chain: inlining + GVN must not duplicate the calls' side
   effects or mis-fold the ternaries. */
static int f(int x) { return x * 3 + 1; }
static int g(int i, int x) { return x - i; }
static int h(int i, int x) { return x ^ (i + 7); }
int main(void) {
  int s = 0, t[8];
  for (int i = 0; i < 8; i++) {
    s += f(s) ? g(i, s) : h(i, s);
    t[i] = s > i ? f(s) : g(i, s);
  }
  int sum = 0;
  for (int i = 0; i < 8; i++) sum += t[i];
  printf("%d %d\n", s, sum);
  return 0;
}

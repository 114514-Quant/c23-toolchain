#include <stdio.h>
// FEATURES: lang.opt.inline lang.type.float-arith lang.type.int-conv
// ORACLE: any
static double avg(double a, double b) { return (a + b) / 2.0; }
static int round_it(double d) { return (int)(d + 0.5); }
int main(void) {
  printf("%d %d\n", round_it(avg(2.0, 5.0)), round_it(avg(1.4, 1.6)));
  return 0;
}

// FEATURES: lang.opt.ssa lang.stmt.switch lang.expr.arith
// ORACLE: any
#include <stdio.h>
/* wide switch with ternary arms: case lowering must survive GVN/loop opts. */
static int step(int s, int i) {
  switch (s % 6) {
  case 0: s += i; break;
  case 1: s -= i ? 2 : 3; break;
  case 2: s ^= i + 1; break;
  case 3: s += s > 10 ? -1 : 5; break;
  case 4: s *= 2; break;
  case 5: s = s / 2 - 1; break;
  default: s += 100; break;
  }
  return s;
}
int main(void) {
  int s = 1;
  for (int m = 0; m < 12; m++)
    for (int i = 0; i < 6; i++)
      s = step(s, i);
  printf("%d\n", s);
  return 0;
}

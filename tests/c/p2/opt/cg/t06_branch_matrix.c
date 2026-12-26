// t06_branch_matrix: compare-and-branch shapes — compound predicates, a switch inside a
// loop, conditional operators and early exits — over a deterministic accumulation.
#include <stdio.h>
// FEATURES: lang.stmt.if lang.stmt.switch lang.expr.relational lang.expr.logical lang.expr.conditional lang.stmt.break-continue
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
int main(void) {
  unsigned long acc = 0;
  for (int i = 1; i <= 40; i++) {
    int t = i % 7;
    switch (t) {
      case 0:
        acc += (unsigned long)i * 3u;
        break;
      case 1:
      case 2:
        acc ^= (unsigned long)i;
        break;
      case 3:
        if (i % 2 == 0 && i > 10) acc += 7u; else acc += 3u;
        break;
      case 4:
        acc += (i < 20) ? (unsigned long)i : (unsigned long)(2 * i);
        break;
      case 5: {
        int j = i;
        while (j % 3 != 0) j++;
        acc += (unsigned long)j;
        break;
      }
      default:
        acc += (i != 35 || i % 5 == 0) ? 1u : 2u;
        break;
    }
    if (acc > 100000u) acc /= 3u;
  }
  int n = 0;
  for (int i = 0; i < 100; i++) {
    if ((i % 3 == 0) ^ (i % 5 == 0)) n++;
    if (i == 77) break;
  }
  printf("%d %lu\n", n, acc);
  return 0;
}

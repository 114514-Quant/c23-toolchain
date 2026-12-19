// p2/opt/loop/nested_loops: nested loops — an outer-loop invariant used in the
// inner loop, an inner trip count that depends on the outer index, and a row
// pointer hoisted out of the inner loop.
// FEATURES: lang.opt.loop lang.stmt.for lang.expr.subscript lang.decl.array-declarator
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long grid[4][5] = {
  { 1, 2, 3, 4, 5 },
  { 6, 7, 8, 9, 10 },
  { 11, 12, 13, 14, 15 },
  { 16, 17, 18, 19, 20 },
};

static long weighted_rows(void) {
  long total = 0;
  for (int i = 0; i < 4; i++) {
    const long *row = grid[i]; /* invariant in the inner loop */
    long rs = 0;
    for (int j = 0; j < 5; j++)
      rs += row[j] * (j + 1);
    total += rs * (i + 1);
  }
  return total;
}

static long triangular(int n) {
  long s = 0;
  for (int i = 0; i < n; i++)
    for (int j = 0; j <= i; j++) /* inner bound depends on outer */
      s += i * 10 + j;
  return s;
}

int main(void) {
  long r1 = weighted_rows();
  long r2 = triangular(4);
  long r3 = triangular(0);
  printf("%ld %ld %ld\n", r1, r2, r3);
  return 0;
}

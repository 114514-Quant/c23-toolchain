// p2/opt/loop/float_no_reassoc: floating-point results must be computed with
// the source groupings and source order — no reassociation, no reordering of
// the loop sum. Values are chosen so the groupings differ.
// FEATURES: lang.type.float-arith lang.type.double-arith lang.stmt.for lang.expr.arith
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static double g1 = 1e16, g2 = -1e16, g3 = 1.0;

int main(void) {
  double r1 = (g1 + g2) + g3; /* 0.0 + 1.0 = 1.0 */
  double r2 = g1 + (g2 + g3); /* 1e16 + (-1e16 + 1) = 1e16 - 1e16 = 0.0 */

  double arr[3] = { 1e16, 1.0, -1e16 };
  double s = 0.0;
  for (int i = 0; i < 3; i++)
    s += arr[i]; /* sequential: (1e16 + 1) - 1e16 = 0.0 */

  double third = 1.0 / 3.0;
  int inv = (third * 3.0 == 1.0); /* IEEE round-to-nearest: 3*fl(1/3) rounds to exactly 1.0 */

  double prod = 0.0;
  double c = 2.5;
  for (int i = 1; i <= 4; i++)
    prod += c * (double)i; /* 2.5, 5.0, 7.5, 10.0 -> 25.0 */

  printf("%d %d %d %d %d\n", (int)r1, (int)r2, (int)s, inv, (int)prod);
  return 0;
}

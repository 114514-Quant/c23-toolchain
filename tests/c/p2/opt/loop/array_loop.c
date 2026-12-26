// p2/opt/loop/array_loop: array indexing inside loops — element stores that a
// later load in the same loop must observe (a[i] += a[0] changes a[0] at i==0),
// forward and reverse element-wise copies, and a sequential in-place update.
// FEATURES: lang.expr.subscript lang.stmt.for lang.expr.assign lang.decl.array-declarator
// ORACLE: gcc
// CFLAGS: -O2
#include <stdio.h>

static long a[8], b[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

int main(void) {
  for (int i = 0; i < 8; i++)
    a[i] = b[i] * 2 + 1; /* a = 3 5 7 9 11 13 15 17 */

  for (int i = 0; i < 8; i++)
    a[i] += a[0]; /* i==0 doubles a[0] to 6; later i must see 6 */

  for (int i = 0; i < 8; i++)
    b[i] = a[7 - i]; /* reverse copy */

  for (int i = 1; i < 8; i++)
    a[i] = a[i - 1] + b[i]; /* loop-carried dependence */

  long s = 0;
  for (int i = 0; i < 8; i++)
    s += a[i] + b[i];
  printf("%ld %ld %ld\n", a[0], b[0], s);
  for (int i = 0; i < 8; i++)
    printf("%ld %ld\n", a[i], b[i]);
  return 0;
}

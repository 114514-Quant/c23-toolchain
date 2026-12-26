// FEATURES: lang.type.bitint lang.expr.relational lang.expr.equality lang.expr.logical
// MODE: run
// ORACLE: clang
// Relational, equality and logical operators on _BitInt operands.
#include <stdio.h>

int main(void) {
  _BitInt(13) a = -5;
  _BitInt(13) b = 3;
  printf("%d %d %d %d\n", a < b, b <= b, a > b, b >= a);
  printf("%d %d\n", a == b, a != b);
  unsigned _BitInt(13) u = 8191;
  unsigned _BitInt(13) v = 8000;
  printf("%d %d\n", u > v, u < v);
  printf("%d\n", u > 100);          // compared as int
  printf("%d %d\n", !u, !a);
  printf("%d %d\n", u && 1, a || 0);
  _BitInt(64) lo = -9223372036854775807wb - 1;
  _BitInt(64) hi = 9223372036854775807wb;
  printf("%d %d\n", lo < hi, lo == hi);
  return 0;
}

// FEATURES: lang.func.recursion lang.func.definition lang.expr.call lang.stmt.if
// ORACLE: any
#include <stdio.h>
static int ack(int m, int n) {
  if (m == 0) return n + 1;
  if (n == 0) return ack(m - 1, 1);
  return ack(m - 1, ack(m, n - 1));
}
int main(void) {
  printf("%d %d %d\n", ack(2, 3), ack(3, 3), ack(3, 5));
  return 0;
}

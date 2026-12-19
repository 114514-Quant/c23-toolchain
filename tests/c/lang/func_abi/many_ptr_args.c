// FEATURES: lang.func.many-args lang.expr.call lang.expr.subscript
// ORACLE: any
#include <stdio.h>
static int sum_at(const int *p1, const int *p2, const int *p3, const int *p4,
                  const int *p5, const int *p6, const int *p7, const int *p8) {
  return *p1 + *p2 + *p3 + *p4 + *p5 + *p6 + *p7 + *p8;
}
int main(void) {
  int v[8] = {10, 20, 30, 40, 50, 60, 70, 80};
  printf("%d\n", sum_at(v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7));
  printf("%d\n", sum_at(&v[7], &v[6], &v[5], &v[4], &v[3], &v[2], &v[1], &v[0]));
  return 0;
}

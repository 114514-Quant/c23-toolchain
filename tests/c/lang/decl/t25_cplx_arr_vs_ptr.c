// FEATURES: lang.decl.complex-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 1, b = 2, c = 3;
  int *x[3] = {&a, &b, &c};   /* array of 3 pointers */
  int m[3] = {4, 5, 6};
  int *y = m;                 /* pointer to int */
  int (*q)[3] = &m;           /* pointer to array of 3 */
  printf("%d %d %d\n", *x[0], *x[2], (*q)[1]);
  printf("%zu %zu\n", sizeof x, sizeof q);
  return 0;
}
